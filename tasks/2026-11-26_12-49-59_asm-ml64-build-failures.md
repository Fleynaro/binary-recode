# Task Execution Report: ASM ML64 Build Failures

## Task Statement

Perform a read-only bulk investigation of the fixture generated at `C:/Users/Fleynaro/AppData/Local/Temp/re-real-migration-vEp9GU`. Its generated manifest selects 395 ASM files, and the full wrapper command `cmd.exe /d /c build_materialized_sources.bat` failed in ML64. The associated background process `bgp_217e6d310001NrajO6YB5fp7sN` may not be visible. Find the actual errors from generated build logs (`.tlog`) or a focused ML64 invocation using the approved temporary directory. Classify each failure as caused by changed companion handling or by pre-existing source/layout issues, and report exact errors, files, and the most practical fix. Do not change source or generated project files, do not start a backend build, and avoid repeating the full manifest build. Coordinate findings quickly.

## Execution Timeline

- 2026-11-26 12:49:59 UTC: Started the read-only investigation and created this report before inspecting build artifacts.
- 12:50 UTC: Confirmed the selected manifest and located the Visual Studio build tree and its `Masm.read.1u.tlog` / `Masm.write.1u.tlog` records. The records contained no persisted ML64 diagnostic text.
- 12:51 UTC: Found that the 395 selected ASM files include 29 same-named `globals/**/default.asm` files mapped to nested object paths whose directories are absent. Sent the finding to the coordinating MASM task while validation continued.
- 12:52 UTC: Assembled all 395 manifest-selected ASM inputs individually to unique object files in the approved temporary directory. All passed in 6.13 seconds.
- 12:53 UTC: Reproduced the mapped nested-output failure for `globals/rdata/std/exception/default.asm`: ML64 returned `fatal error A1000:cannot open file` for the expected `.obj` destination. Confirmed the generated output directory does not exist, sent the root cause and fix recommendation to the coordinating task, and removed all 396 probe object files.
- 12:53 UTC: The coordinator separately reported that the unchanged 395-source manifest assembled and linked successfully under Ninja with shortened object paths. This is peer corroboration, not a build run by this investigation.

## Implementation Details

- No source, generated project, or build inputs were modified. Only this task report was created/updated in the repository; temporary ML64 object outputs were created under the explicitly approved `C:/Users/Fleynaro/AppData/Local/Temp/kilo` and then removed.
- The fixture manifest, `recode/build/materialized_sources.json`, selects ASM under `asm`, `functions`, `functions.asm`, `classes`, `globals`, and `types`. The failed build's `Masm.read.1u.tlog` contains 395 source inputs. The corresponding `Masm.write.1u.tlog` shows unique function and root ASM objects mapped to the flat target output directory, but repeated global `default.asm` basenames mapped below hashed, source-path-derived subdirectories.
- All 29 `globals/**/default.asm` files identify themselves as generated companions to the matching `default.cpp`. The sampled generated files contain only the companion comments, `OPTION CASEMAP:NONE`, `.code`, and `END`; their corresponding global C++ sources contain the actual data definitions. For example, `C:/Users/Fleynaro/AppData/Local/Temp/re-real-migration-vEp9GU/recode/globals/rdata/std/exception/default.cpp` defines `vftable` and `vftable_meta_ptr`, while its ASM companion is an empty stub.
- The changed companion publisher intentionally writes an empty MASM artifact for a global-only translation unit in [`runtime/rpc/backend_source_rpc_masm.cppm`](../runtime/rpc/backend_source_rpc_masm.cppm#L458-L470). The generated-source CMake selection then treats every selected same-base `.asm` as an alternate definition and removes the sibling C++ source from both source lists in [`sdk/patch/recode_materialized_sources.cmake`](../sdk/patch/recode_materialized_sources.cmake#L264-L277). For global stubs, this creates both the duplicate-basename output-layout failure and an incorrect suppression of the actual C++ global definitions.
Affected fixture ASM paths (29):

- `recode/globals/_RDATA/_global/default.asm`
- `recode/globals/data/UnDecorator/default.asm`
- `recode/globals/data/_global/default.asm`
- `recode/globals/data/acrt/default.asm`
- `recode/globals/data/acrt/locale/default.asm`
- `recode/globals/data/scrt/default.asm`
- `recode/globals/data/snapshot/default.asm`
- `recode/globals/data/snapshot/output/default.asm`
- `recode/globals/data/std/bad/exception/RTTI/default.asm`
- `recode/globals/data/std/exception/RTTI/default.asm`
- `recode/globals/data/type/info/RTTI/default.asm`
- `recode/globals/data/vcrt/default.asm`
- `recode/globals/fptable/_global/default.asm`
- `recode/globals/pdata/_global/default.asm`
- `recode/globals/rdata/_global/default.asm`
- `recode/globals/rdata/acrt/default.asm`
- `recode/globals/rdata/acrt/locale/default.asm`
- `recode/globals/rdata/acrt/stdio/default.asm`
- `recode/globals/rdata/guard/default.asm`
- `recode/globals/rdata/std/bad/exception/default.asm`
- `recode/globals/rdata/std/bad/exception/RTTI/default.asm`
- `recode/globals/rdata/std/exception/default.asm`
- `recode/globals/rdata/std/exception/RTTI/default.asm`
- `recode/globals/rdata/type/info/default.asm`
- `recode/globals/rdata/type/info/RTTI/default.asm`
- `recode/globals/rsrc/_global/default.asm`
- `recode/globals/tdb/_global/default.asm`
- `recode/globals/text/guard/default.asm`
- `recode/globals/text/switchD/n_1400011f9/default.asm`
- The manifest failure is therefore not an invalid MASM instruction emitted by the changed memory-read renderer. The changed companion behavior introduces empty global ASM siblings; the generated Visual Studio target maps those repeated basenames to nested object destinations but does not create the output directories before ML64 writes there.
- Most practical fix: do not emit or select empty global-only ASM companions as implementation alternatives, and do not suppress their same-base `.cpp` files. Restrict companion selection/sibling suppression to function or class ASM implementations that actually replace C++ function bodies. If global ASM must remain supported, the build integration must instead ensure each MASM object has a unique flat output filename or create the expected per-source object directories before invoking ML64.

## Problems and Resolutions

- The wrapper's console output was unavailable with the background process and the discovered `.tlog` files retained source/output tracking rather than compiler diagnostics. Resolved by using the tlog mapping to select the affected global ASM inputs and reproduce ML64 with the mapped nested-output layout in the approved temp directory.
- The first targeted direct compile used the approved temp path and succeeded; compiling all 395 selected sources to unique flat temp object paths likewise produced no source-level failures. A second focused probe used an absent nested output directory and produced ML64 error `fatal error A1000:cannot open file : C:\Users\Fleynaro\AppData\Local\Temp\kilo\ml64-nested-probe\build\.cmake-readonly-sources\ReCodeMaterializedSources.dir\Release\7DF97EB0E37D6D8952494E09D16F018A\RE-REAL-MIGRATION-VEP9GU\RECODE\GLOBALS\RDATA\STD\EXCEPTION\DEFAULT.ASM.OBJ`. This reproduces the output-path failure without writing into the generated project.
- Read-only checks confirmed the expected actual build output directory `...ReCodeMaterializedSources.dir\Release\7DF97EB0E37D6D8952494E09D16F018A\RE-REAL-MIGRATION-VEP9GU\RECODE\GLOBALS\RDATA\STD\EXCEPTION` is absent. The corresponding source was [`recode/globals/rdata/std/exception/default.asm`](C:/Users/Fleynaro/AppData/Local/Temp/re-real-migration-vEp9GU/recode/globals/rdata/std/exception/default.asm); the tlog expects output `...DEFAULT.ASM.OBJ` beneath that missing directory.
- No full wrapper build was repeated, no backend build was started, and no source/project modification was made. The direct cause is the changed companion selection combined with the generated MASM object-output layout, not a source syntax problem.

## Validation

- Read the generated fixture manifest and `Masm.read.1u.tlog` / `Masm.write.1u.tlog`; confirmed 395 recorded selected ASM inputs and nested output paths for the 29 global `default.asm` companions.
- Single-file ML64 source check passed (one input; no source diagnostics):

  ```powershell
  & 'C:\Program Files\Microsoft Visual Studio\18\Insiders\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x64\ml64.exe' /c /nologo /Fo'C:\Users\Fleynaro\AppData\Local\Temp\kilo\global_default_probe.obj' 'C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-vEp9GU\recode\globals\text\switchD\n_1400011f9\default.asm'
  ```

- Focused bulk ML64 validation passed: PowerShell recursively enumerated `*.asm` under `asm`, `functions`, `classes`, `globals`, and `types`, excluded `build` subtrees, included `functions.asm` if present, asserted exactly 395 unique inputs, and invoked the following command for each input with an incrementing `NNN` object name. Result: **395 inputs, 0 failures, 6.13 seconds**.

  ```powershell
  & 'C:\Program Files\Microsoft Visual Studio\18\Insiders\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x64\ml64.exe' /c /nologo "/FoC:\Users\Fleynaro\AppData\Local\Temp\kilo\asm_probe_NNN.obj" <manifest-selected-asm-path>
  ```

- Output-path failure reproduction behaved as expected: invoked ML64 on `recode/globals/rdata/std/exception/default.asm` with the equivalent nested output path under the approved temp directory while its parent directory was absent. Result: **exit code 1**, `fatal error A1000:cannot open file` on the `.ASM.OBJ` output destination.
- Verified the corresponding generated-project output parent is absent using `Test-Path`; inspected all 29 global companion markers with Grep. Removed all 396 ML64 probe `.obj` outputs from the approved temp directory after validation.
- Did not rerun `cmd.exe /d /c build_materialized_sources.bat`; this would duplicate the full manifest build, was explicitly disallowed, and was unnecessary after reproducing the ML64 destination failure. No backend build, tests, formatting, or source edits were performed.

## Performance and Process Reflection

- Estimated total wall-clock duration: approximately 3 minutes from the supplied 12:49:59 UTC start time to final report completion.
- Approximate time distribution: about 2 minutes inspecting fixture/build metadata and correlating tlogs; under 1 minute running focused ML64 and updating the report. Report authoring occurred at task start and completion; no source implementation was required.
- Validation command counts: one individual successful ML64 probe; one 395-input ML64 sweep (395 invocations; 6.13 seconds total); one intentional ML64 output-path failure reproduction. No command was retried.
- The only build-like validation was the direct 395-source assembler sweep, not the CMake/MSBuild manifest build. It maximized source-level coverage while avoiding relinking, full build setup, and changes to generated build outputs. No full backend build was started.
- The coordinating task independently reported a Ninja build of the unchanged 395-source manifest using shortened object paths: all ASM compiled and the executable linked (115,712 bytes). This supports the output-layout diagnosis; it was not run by this investigation and is not counted as its validation command.
- The background build process was not visible to this session. Tlog inspection plus a focused path reproduction recovered the actionable diagnosis without polling or rerunning the full wrapper. There were no worktree/rebase conflicts; the shared worktree contained concurrent MASM task changes, which were left untouched.
- All temporary object files (396) were removed immediately after the checks. No waiting on external services or process polling occurred.

## Final Outcome

- Identified the exact failure class and affected inputs: ML64 cannot create the generated nested `.obj` outputs for 29 same-basename global companion ASM files because their output directories are absent. The diagnostic is `fatal error A1000:cannot open file` on the output object path; all 395 ASM source files pass when compiled to flat unique temp outputs.
- Classification: the newly emitted/selected global companion stubs trigger the failure in the generated source-build layout. There is no evidence of malformed MASM source in this fixture. The same stubs also cause CMake to drop their real global C++ siblings.
- Recommended fix is to exclude global-only empty ASM companions from implementation selection/sibling suppression and retain their `.cpp` definitions. No fix was applied because this was a read-only investigation.
- No remaining evidence-gathering blockers. The exact wrapper console transcript itself was not available, so the `A1000` text is from the focused reproduction, correlated to the wrapper's tlog-mapped output path; the wrapper was intentionally not rerun.
