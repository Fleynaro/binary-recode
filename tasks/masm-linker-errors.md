# MASM Build and Link Error Report

## Current Unresolved Linker Errors

None. Attempt 8 assembled and linked every manifest-selected MASM source successfully. The resulting x64 Windows console executable is `C:\RE\projects\masm-analysis-20261125\recode\build\bin\ReCodeMaterializedSources.exe` (108,544 bytes). `dumpbin /headers` returned exit code 0 and confirmed the PE signature, x64 machine type (`8664`), entry point, and Windows CUI subsystem.

## Current Assembly Blocker

None. Attempt 8 assembled all 350 manifest-selected `.asm` files and reached link successfully.

## Attempt History

### Attempt 1 - 2026-11-25

- Command: `cmd.exe /d /c build_materialized_sources.bat` from the generated `recode/build` directory.
- Result: exit code 1 after 5.48 seconds. CMake selected 346 materialized `.asm` files and confirmed that no `.h` or `.cpp` files were compiled.
- Assembly diagnostic: ML64 A2070 at `functions/FUN_1400010C0/FUN_1400010C0.asm:13`, `MULSS XMM1, dword ptr [14000C390h]`.
- Resolution: the address was absent from the reference projection. The generalized resolver now maps standalone numeric memory operands inside initialized, file-backed readable non-executable sections to an exported section anchor plus the exact offset. The regenerated source used `[recode_rdata_start + 390h]`.
- Link stage: not reached.
- Full log: [masm-build-attempt-01.log](masm-build-attempt-01.log).

### Attempt 2 - 2026-11-25

- Command: `cmd.exe /d /c build_materialized_sources.bat` from the generated `recode/build` directory.
- Result: exit code 1 after 3.32 seconds. CMake again selected 346 `.asm` files only.
- Assembly diagnostic: ML64 A2070 at `functions/FUN_1400011E0/FUN_1400011E0.asm:22`, `LEA RDX,[140000000h]`.
- Resolution: exact preferred-image-base `LEA` operands now use the linker-provided `__ImageBase`. The regenerated file contains `LEA RDX,[__ImageBase]`. Two other targets now use their generated function identities and the normal MSVC mangler. The remaining target, executable padding at `0x140005040`, now uses the generic `__ImageBase + RVA` relocation after the indexed function lookup proves that no generated function owns it. The refreshed tree contains no standalone absolute numeric `LEA` operands.
- Link stage: not reached.
- Full log: [masm-build-attempt-02.log](masm-build-attempt-02.log).

### Attempt 3 - 2026-11-25

- Command: `cmd.exe /d /c build_materialized_sources.bat` from the generated `recode/build` directory.
- Result: exit code 1 after 6.13 seconds. CMake selected exactly 346 files in `selected` mode and explicitly reported that it would compile no `.h` or `.cpp` files.
- Assembly diagnostic: ML64 A2008 at `functions/FUN_1400028C4/FUN_1400028C4.asm:171`, `syntax error : INT3`.
- Link stage: not reached. The full log is [masm-build-attempt-03.log](masm-build-attempt-03.log).

### Attempt 4 - 2026-11-25

- Command: `cmd.exe /d /c build_materialized_sources.bat` from the generated `recode/build` directory.
- Result: exit code 1 after 18.87 seconds. CMake selected exactly 346 files in `selected` mode and explicitly reported that it would compile no `.h` or `.cpp` files. ML64 compiled the selected assembly inputs and MSBuild reached the executable link.
- Link diagnostics: six distinct unresolved external symbols, detailed in the current section above. Repeated LNK2001 diagnostics for a symbol are grouped by symbol and referencing object.
- Full log: [masm-build-attempt-04.log](masm-build-attempt-04.log).

### Attempt 5 - 2026-11-25

- Command: `cmd.exe /d /c build_materialized_sources.bat` from the generated `recode/build` directory.
- Result: exit code 1 after 26.36 seconds. CMake selected exactly 350 sources in `selected` mode; the manifest rules selected `.asm` files only, and CMake confirmed that no `.h` or `.cpp` files would be compiled. The fallback entry is now staged under `recode/asm/` and selected by the manifest.
- Assembly diagnostics: none. ML64 compiled all selected ASM inputs.
- Link diagnostics: four unresolved external symbols, detailed in the current section above. Three previously reported identities are now resolved; two remaining identities have different caller-side decorations and require comparing their refreshed caller references against definition `PUBLIC` symbols. One new missing identity is `FUN_140002E68`.
- Full log: [masm-build-attempt-05.log](masm-build-attempt-05.log).

### Attempt 6 - 2026-11-25

- Command: `cmd.exe /d /c build_materialized_sources.bat` from the generated `recode/build` directory.
- Result: exit code 1 after 3.07 seconds. CMake selected exactly 350 manifest-listed `.asm` sources in `selected` mode and explicitly confirmed that no `.h` or `.cpp` files were compiled. ML64 assembled the full selection without diagnostics.
- Link diagnostics: the four Attempt 5 symbols are resolved after refreshing their target definitions before their callers. Two other stale caller symbols remain: `FUN_140002AFC` is defined as `?FUN_140002AFC@@YAPEA_KXZ`, while old callers request `?FUN_140002AFC@@YA_JXZ`; `FUN_140002E08` is defined as `?FUN_140002E08@@YAPEA_KXZ`, while old callers request `?FUN_140002E08@@YAXXZ`. All functions are being republished now that generated declarations are stable, followed by another full manifest build.
- Full log: [masm-build-attempt-06.log](masm-build-attempt-06.log).

### Attempt 7 - 2026-11-25

- Command: `cmd.exe /d /c build_materialized_sources.bat` from the generated `recode/build` directory.
- Result: exit code 1 after 32.01 seconds. CMake selected exactly 350 manifest-listed `.asm` sources in `selected` mode and explicitly confirmed that no `.h` or `.cpp` files were compiled. ML64 assembled the selection and MSBuild reached linking.
- Link diagnostics: five unresolved symbol identities, now listed above. Attempt 6's two identities were fixed or replaced by later regenerated definitions; the full source refresh changed several C++ declarations again, so the caller/definition ABI names remain inconsistent. The full build log is [masm-build-attempt-07.log](masm-build-attempt-07.log).

### Attempt 8 - 2026-11-25

- Command: `cmd.exe /d /c build_materialized_sources.bat` from `C:\RE\projects\masm-analysis-20261125\recode\build`.
- Result: exit code 0 in 19.59 seconds. The generated manifest selected exactly 350 MASM inputs. The CMake configure output explicitly stated that the executable compiles no `.h` or `.cpp` files.
- Input audit: the active staged template `recode/sdk/patch/materialized_sources.json.in` matches generated `build/materialized_sources.json` byte-for-byte. Parsed `ReCodeMaterializedSources.vcxproj` contains 350 `<MASM Include="...asm">` inputs, zero `ClCompile` inputs, zero `ClInclude` inputs, and no missing or unexpected paths versus the manifest path rules.
- Link result: `ReCodeMaterializedSources.exe` was produced (108,544 bytes). `dumpbin /headers` returned 0, confirming a valid PE signature, x64 machine, entry point, and Windows CUI subsystem.
- Assembly and link diagnostics: none. The full output is [masm-build-attempt-08.log](masm-build-attempt-08.log).
