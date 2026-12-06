# Task Execution Report: Preserve Function Names in ASM-Only Output

## Task Statement

Make `.asm` output for functions generated without decompilation use the same analyzed/original names and, as far as possible, the same assembly as output generated after decompilation. Names such as `FUN_1400072A0` must not turn into synthetic `__recode_local_function_function_asm_...` names. Apart from ABI or mangling suffixes needed to represent prototypes and keep symbols unique, function assembly should match the decompiled-generation result. ASM generation must not depend on generated `.cpp` contents or prior decompilation.

Validate with the `dev:extension:test_analyzers_integration_no_pdb` profile in a fresh project. The user specified this comparison workflow: generate ASM-only through the queued RPC, initialize Git in the project and commit all `.asm` files, run full decompilation so ASM companions regenerate, then diff and fix discrepancies. Do not test the Courier Shift game for this task. The attached screenshot showed `FUN_1400072A0.asm` with empty code in the earlier report; the later screenshot showed the same path with decoded instructions but a synthetic public/procedure symbol, which motivated preserving the original function name.

## Execution Timeline

- 2026-12-06 13:28 UTC: Started the task and traced the ASM-only function linkage path and existing source publication flow.
- During implementation: Added analyzed-name-based MASM/COFF names and changed post-decompilation companion publication to use the same ASM-only snapshot path, without passing generated C++ text or C++ linker metadata.
- Validation milestone: Ran the no-PDB analyzer integration profile in a fresh project; migration completed and the queued `regenerateAllFunctionAssembly` task 191 completed for 343 functions.
- Comparison milestone: Initialized Git in `C:\RE\projects\test-analyzers-asm-only-diff-20261206`, committed only the 369 existing `.asm` files as `20e3a51` (`ASM-only baseline`), then queued full decompilation as coordinator task 535. It completed for all 342 functions that still needed decompilation.
- 2026-12-06 14:02 UTC: Confirmed that all 343 function `.asm` files are byte-identical to the baseline, checked symbol resolution, assembled all function `.asm` files with ML64, and recorded the three non-function ASM section changes.

## Implementation Details

- [backend_source_rpc_masm.cppm](../runtime/rpc/backend_source_rpc_masm.cppm) now builds function symbols from the analyzed function name (falling back to `FUN_<entry>`), namespace, and a stable ABI-shaped suffix. A trailing address disambiguator keeps ordinary named functions unique. Definitions and references use this same name. Normal function output no longer uses the synthetic `local_function_link_name(..., "function-asm")` identity.
- [backend_source_rpc_publication.cppm](../runtime/rpc/backend_source_rpc_publication.cppm) now creates a metadata-only ASM companion request after a `.cpp` is published and marks it `assembly_only`. The companion consumes analyzed function and instruction snapshots rather than C++ source contents or generation-specific C++ linkage metadata. This makes ASM-only regeneration and post-decompilation regeneration share one path.
- ASM telemetry marks the assembly-only path and records `cpp_source_read=false`. RPC docs in [API.md](../runtime/rpc/API.md) and [api-reference.md](../runtime/rpc/python/docs/api-reference.md) describe the naming and disambiguation behavior.
- No MASM renderer changes were needed. The user's baseline commit contains only `.asm` files; C++ output from the later decompilation remains outside that baseline.

## Problems and Resolutions

- The first validation attempt used `Get-Command ml64.exe` and failed because ML64 was not on `PATH` (under one second). Located the installed Visual Studio tool and reran using its explicit `ml64.exe` path.
- Windows PowerShell 5.1 does not provide `[IO.Path]::GetRelativePath`; the first path calculation for staging the baseline failed. Replaced it with a root-relative substring calculation and committed the intended set of files.
- Git reported line-ending normalization warnings while reading the Windows project. Used `git -c core.autocrlf=false` for comparisons so line endings did not create false diff results.
- Three non-function ASM files differ after decompilation: `recode/asm/Headers.asm`, `recode/asm/pdata.asm`, and `recode/asm/rdata.asm`. Their differences add resolved function references and unwind metadata where the ASM-only baseline had raw bytes or unresolved-reference directives. All 343 function ASM files are unchanged. These section outputs are not function-body ASM and do not indicate a C++ read in the ASM companion path.

## Validation

- Profile: `pnpm run dev:extension:test_analyzers_integration_no_pdb -- --project-dir-override 'C:\RE\projects\test-analyzers-asm-only-diff-20261206'`, from the paired VS Code checkout, with `CMAKE_BUILD_PARALLEL_LEVEL=4` and `RECODE_DISABLE_PDB=1`. Passed; the integration migration reached ready status. The profile was run three times over the implementation iterations (approximately 90 s, 34 s, and 34 s; approximately 158 s total). Repeated runs were used because the symbol implementation and companion publication path each changed after earlier validation.
- Queued RPC `taskQueue/regenerateAllFunctionAssembly {}`: task 191 completed with `resultKey=all_function_asm_artifacts_complete`; 343 ASM artifacts were generated before decompilation.
- Queued RPC `taskQueue/startDecompileAll {}`: coordinator task 535 completed with `resultKey=all_internal_functions_and_sources_complete`; 342/342 pending function jobs completed.
- Baseline: `git init` in the fresh project; commit `20e3a51` contains 369 `.asm` files and no non-ASM files. After full decompilation, no `.asm` files were untracked.
- Function comparison: `git -c core.autocrlf=false -C <project> diff --name-only asm-only-baseline -- recode/functions` returned no paths (343 function files, byte-identical). `git diff --name-only ... -- '*.asm'` returned only `Headers.asm`, `pdata.asm`, and `rdata.asm`.
- Assembly: a PowerShell loop ran `C:\Program Files\Microsoft Visual Studio\18\Insiders\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x64\ml64.exe /nologo /c /FoNUL <function.asm>` for every `.asm` under `recode/functions`. Result: 343 files, 0 failures; the command took about 4.4 s including enumeration and output collection.
- Symbol checks: 343 unique `PUBLIC` names and 343 unique `PROC` names; 280 function `EXTERN` references, zero unresolved references; zero function files containing the synthetic `__recode_local_function_function_asm_` spelling.
- `git diff --check` in the baseline project passed. No executable link/run or Courier Shift game test was part of this task.

## Performance and Process Reflection

- Wall-clock elapsed from report creation at 13:28:05 UTC to the final check at 14:02 UTC was approximately 33 min 55 s. Time spent in editing and manual investigation was not separately instrumented; the three profile runs account for approximately 158 s of measured validation time, and the final MASM check took about 4.4 s. The remaining elapsed time included implementation iterations, migration/RPC setup, diff inspection, and user steering; exact durations for those parts were not captured.
- The no-PDB profile was the broad required integration check and was run three times at meaningful milestones, rather than after each small edit. The final function-only ML64 loop gave fast focused feedback. No parallel agents or worktree conflicts occurred.
- The first ML64 lookup and PowerShell relative-path attempt cost a few seconds each. Supplying the explicit compiler path and using PowerShell-compatible path handling would remove those retries in a similar task.

## Final Outcome

ASM-only function generation now uses analyzed names and no generated C++ inputs. In the specified baseline-versus-full-decompilation workflow, all 343 function `.asm` outputs matched byte-for-byte, all assembled with ML64, and all 280 inter-function references resolved. Three non-function PE section ASM artifacts gained resolved symbolic references/unwind metadata after decompilation; these remain the only `.asm` diffs. No Courier Shift game or generated executable was tested.
