# Migration Projects and MASM Fixture Investigation

## Task Statement

Perform a read-only investigation in the existing paired worktree `C:/RE/wt/masm-compileability-base` only. Report the existing migration projects, frontend launch-script flags, the procedure for using `rpc-agent` to decompile every fixture function (using prior task reports), accurate project paths and manifest/build invocation, and evidence from existing artifacts or build logs for the 11 hashed symbols, giving exact matches where possible. Do not launch a profile, edit implementation, or mutate project data; the main agent owns execution. Send findings as soon as they become available.

## Execution Timeline

- 2026-11-23 17:09:46 UTC: Began inspection and confirmed the paired worktree's backend checkout is `re/`; no project/profile was launched.
- 2026-11-23 17:10 UTC: Read the current MASM implementation/linker task reports, migration launcher scripts, the Runtime RPC API, and prior decompile-all task reports.
- 2026-11-23 17:11 UTC: Inspected the retained final MASM project manifest, generated MASM sidecars, and authoritative post-alias-removal linker log. Matched every missing short symbol to its referenced fixture function and the actual `PUBLIC` label in that function's sidecar.
- 2026-11-23 17:13 UTC: Checked six persisted migration project markers/manifests and the frontend's named migration paths. Verified the retained MASM workspace has its generated MSBuild project and log but no linked executable.
- 2026-11-23 17:15 UTC: Completed initial report review and delivered early findings to the main session.
- 2026-11-23 17:29:13 UTC: Final status check confirmed the concurrent MASM backend/test/documentation edits and sibling reports remained untouched. Completed the final report update.

## Implementation Details

- Investigation-only task. This report is the sole file created by this task. The backend Git checkout is `C:\RE\wt\masm-compileability-base\re`; the paired frontend is `C:\RE\wt\masm-compileability-base\re-vscode`, as declared by [`masm-compileability-base.code-workspace`](../../masm-compileability-base.code-workspace). No project data, launch profile, RPC method, build, or executable was run.

### Existing Project Roots and Launch Flags

The frontend package's `dev:extension:migration` script builds the frontend and paired real backend, packages the extension, and calls `launch-real-extension.mjs --migration`; see [`package.json`](../../re-vscode/package.json). The real launcher accepts `--source <archive.gzf>` or `--source=<archive.gzf>` and `--project-dir <folder>` or `--project-dir=<folder>`; each may appear once. `--source` is migration-only. A valid existing `<project-dir>\.recode\project.json` causes the requested migration launch to reuse that project in ready/open mode instead of importing again. A new selected destination must be empty; an occupied unmarked directory is rejected. Without `--source`, the default source is `<paired-backend-root>\tests\data\test_analyzers_integration.exe.gzf`. There is no separate user-facing `--profile` flag on this package script: the package script supplies `--migration` to the launcher.

The following persisted migration projects and materialized-source manifests were present at inspection time. Each listed root had `.recode/project.json`, `recode/build/materialized_sources.json`, and the generated `recode/build/build_materialized_sources.bat`:

| Project root | Project identity / imported image | Manifest mode |
|---|---|---|
| `C:\RE\projects\migration-profile-fixtures-20261121` | `migration-project-609805214764200`, `test_analyzers_integration.exe`, bundled GZF `C:/RE/re/tests/data/test_analyzers_integration.exe.gzf` | `all`, all headers, no path rules |
| `C:\RE\projects\test_analyzers_integration_no_pdb` | `migration-project-664758088251100`, `test_analyzers_integration.exe`, custom no-PDB GZF `C:/Users/Fleynaro/test_analyzers_integration_no_pdb.exe.gzf` | `all`, all headers, no path rules |
| `C:\RE\projects\courier-shift` | `migration-project-620399273026800`, `CourierShift.exe`, `C:/Users/Fleynaro/CourierShift.exe.gzf` | `all`, all headers, no path rules |
| `C:\RE\projects\invoke-clean-migration-20261118` | `migration-project-434440854077900`, `test_analyzers_integration.exe`, bundled GZF | `all`, all headers, no path rules |
| `C:\RE\projects\invoke-clean-migration-sret-abi-20261119` | `migration-project-438511655935400`, `test_analyzers_integration.exe`, bundled GZF | `all`, all headers, no path rules |
| `C:\RE\projects\type-propagation-debug-20261119` | `migration-project-451993751855600`, `test_analyzers_integration.exe`, bundled GZF | `all`, all headers, no path rules |

The source package also defines hard-coded launch helpers for `C:\RE\projects\test_analyzers_integration` and `C:\RE\projects\gta5`; both directories were absent at inspection. The no-PDB and courier-shift paths were present. The source tree for the MASM experiment is a separate retained temp project described below, not one of those persistent `C:\RE\projects` roots.

For a deliberate fresh migration at a chosen destination using the bundled fixture, the recorded invocation shape is:

```powershell
pnpm run dev:extension:migration -- --project-dir "C:\path\to\empty-project"
```

For an explicit archive, add `--source "C:\path\to\fixture.gzf"`. To reuse an already imported project instead, pass its root as `--project-dir`; the script will detect `.recode/project.json` and open it without scheduling another migration. These are documented invocation forms only; none was launched for this task.

### Read-Only RPC Procedure to Decompile the Fixture

`runtime/rpc/API.md` documents the all-functions operation. From the backend checkout, first discover and explicitly choose the live instance whose `worktree` is `C:\RE\wt\masm-compileability-base\re`; do not select an instance by process name or use another checkout. The documented procedure for the main agent is:

```bat
runtime\rpc\rpc-agent.bat discover
runtime\rpc\rpc-agent.bat call <instanceId> project/status
runtime\rpc\rpc-agent.bat call <instanceId> taskQueue/status
runtime\rpc\rpc-agent.bat call <instanceId> taskQueue/startDecompileAll
runtime\rpc\rpc-agent.bat call <instanceId> taskQueue/status
```

`taskQueue/startDecompileAll` takes `{}` (the agent may omit the empty params argument) and returns `{queue, taskId, coalesced, newRun}`. Wait until the index/backfill is ready, then verify the project coordinator's eligible/completed/failed counts in `taskQueue/status`. For the exact run record, call `taskQueue/runs` with its returned `taskId` and inspect the latest run's terminal state. Because nested command-line JSON quoting is unreliable under `cmd.exe`, use `call-file` or UTF-8 `call-base64` for that parameterized request. `decompiler/get` only ensures an individual function artifact; do not send hundreds of separate calls when the durable project coordinator is the intended all-functions operation. The API describes the coordinator as paging indexed body-backed internal functions in batches of at most 2,000, not loading the full function catalog into RAM.

Historical real migration runs against the bundled 408-function fixture reported 356 eligible/body-backed internal functions; examples completed 356/356 with zero failures in 8.231 seconds ([migration validation report](2026-11-07_01-49-00_migration-materialized-source-validation.md)) and 18.471 seconds ([decompilation performance report](2026-11-04_01-23-15_decompilation-and-test-performance.md)). Those are prior observations, not a claim about a future runtime's count or progress. “All” here means every currently eligible internal function, not external/imported entries in the workspace function total.

### MASM Fixture Paths, Manifest, and Build Invocation

The retained MASM migration project is `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-aRYqii` (project ID `migration-project-806264087531200`). Its marker records the bundled GZF inside this worktree at `C:/RE/wt/masm-compileability-base/re/tests/data/test_analyzers_integration.exe.gzf`. The generated source tree is `<project>\recode`; the materialized-source build directory is `<project>\recode\build`.

The present manifest [`materialized_sources.json`](<C:/Users/Fleynaro/AppData/Local/Temp/re-real-migration-aRYqii/recode/build/materialized_sources.json>) is:

```json
{
  "mode": "all",
  "includeAllHeaders": true,
  "pathRules": [
    { "path": "functions", "extensions": [".cpp"], "action": "exclude" },
    { "path": "functions", "extensions": [".asm"], "action": "include" }
  ]
}
```

Thus it compiles all headers and non-function C++ sources, excludes function `.cpp` files, and uses their `.asm` companions. The generated target project remains at `recode/build/.cmake-readonly-sources/ReCodeMaterializedSources.vcxproj`. The accurate previously used command is `cmd.exe /d /c build_materialized_sources.bat` with working directory `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-aRYqii\recode\build` (equivalently the command can be run from the project root as `cmd.exe /d /c recode\build\build_materialized_sources.bat`). The checked-in template [`build_materialized_sources.bat.in`](../sdk/patch/build_materialized_sources.bat.in) configures the VS 2026 x64 generator and builds `ReCodeMaterializedSources` and `ReCodeImportedApiFixture` in Release with four parallel build workers. This build was not run again.

The existing post-alias-removal transcript is `C:\Users\Fleynaro\AppData\Local\Temp\masm-materialized-build-no-alternatename.log`. It reaches link and ends with `LNK1120: 59 unresolved externals`; it has no successful `ReCodeMaterializedSources.exe`. The companion MSBuild project is present, but the expected EXE path is absent. The linked [59-symbol inventory](2026-11-23_16-42-08_document_migration_link_errors.md) records 113 symbol diagnostics (54 `LNK2019`, 59 `LNK2001`) across those 59 unique unresolved names. The earlier report [MASM compileability base](2026-11-23_02-38-33_masm-compileability-base.md) describes a different pre-alias-removal success (356 `.asm` files and an EXE); it is not the final post-removal result and should not be used to claim this current manifest/log linked.

### Exact Hashed-Symbol Clues in Retained Sidecars

The 11 unresolved hash names are not merely untraceable linker strings. In each caller `.asm`, the `CALL recode_masm_*` is followed by a generated comment mapping it to a `FUN_...` target and full-name prefix. The corresponding target sidecar's actual `PUBLIC` line has a different hash from the caller's `EXTERN`/`CALL`. This is direct identity-mismatch evidence from co-located artifacts; it does not alone establish why the names diverged (for example, source revision/freshness was not established).

| Unresolved hash requested by caller | Caller object/function | Target named by caller sidecar comment | Target sidecar's actual `PUBLIC recode_masm_*` |
|---|---|---|---|
| `recode_masm_4BEC4E32A2D763DE` | `FUN_1400028C4`, `_invalid_parameter_internal` | `FUN_14000266C` (`value@global_void...`) | `FUN_14000266C.asm`: `recode_masm_57E457F88875740F` |
| `recode_masm_303E9E02C6AF875D` | `FUN_140002C18`, `construct_ptd_array` | `FUN_140002B90` (`operator_lambda_0ae27...`) | `FUN_140002B90.asm`: `recode_masm_CB1A23CA239DE1E0` |
| `recode_masm_95F6D7D018E464F1` | `FUN_140002C18`, `construct_ptd_array` | `FUN_140002BD0` (`operator_lambda_aa87...`) | `FUN_140002BD0.asm`: `recode_masm_721C965B14BAE6A8` |
| `recode_masm_D16B8A7A8D5D2CDD` | `FUN_140002FDC`, `acrt::uninitialize_locale_` | `FUN_140002F60` (`operator_lambda_410d79...`) | `FUN_140002F60.asm`: `recode_masm_CCCC12FD70067FBA` |
| `recode_masm_DE865CD012F6B38A` | `FUN_140003104`, `common::exit_` | `FUN_14000300C` (`operator_lambda_d80eee...`) | `FUN_14000300C.asm`: `recode_masm_B20BBE4CA36065AF` |
| `recode_masm_11C416248DC97495` | `FUN_1400032D0`, `__recode_local_function_ram_1400032d0` | `FUN_140003288` (`operator_lambda_450d76...`) | `FUN_140003288.asm`: `recode_masm_8B69E9945D14EE29` |
| `recode_masm_A49DEA35CD6536E7` | `FUN_1400051DC`, `_execute_onexit_table_` | `FUN_140005088` (`operator_lambda_7777bc...`) | `FUN_140005088.asm`: `recode_masm_77EA1E968FC101BF` |
| `recode_masm_4A443E93B55E2427` | `FUN_140009A08`, alias `recode_masm_CA6D42BB91474EA9` | `FUN_14000996C` (`operator_lambda_842d9f...`) | `FUN_14000996C.asm`: `recode_masm_BA8EEBB465300BF4` |
| `recode_masm_351227DE94A0364A` | `FUN_140009AEC`, `common::flush_all_` | `FUN_140009A08` (`operator_lambda_886d6c...`) | `FUN_140009A08.asm`: `recode_masm_CA6D42BB91474EA9` |
| `recode_masm_78D11C2D8E352DF8` | `FUN_14000A128`, `_commit_` | `FUN_14000A09C` (`operator_lambda_a37b2b...`) | `FUN_14000A09C.asm`: `recode_masm_8C1ACA079137ABD6` |
| `recode_masm_222FE49A7FF23C89` | `FUN_14000B02C`, `_close_internal_` | `FUN_14000AFB4` (`operator_lambda_ad8af0...`) | `FUN_14000AFB4.asm`: `recode_masm_4663B59C102B63D1` |

One related un-hashed unresolved identity provides another exact pointer: the linker says `?operator_@_lambda_f03950bc5685219e0bcd2087efbe011e@@YAHXZ` is referenced in `FUN_140005088`; its retained sidecar explicitly annotates the call target as `FUN_1400050C4` and the same full decorated operator. This is separate from the 11 hash requests, and the `FUN_1400050C4` sidecar is not among the retained MASM `PUBLIC` definitions found by the scan. The report's inventory also gives the remaining requester contexts for all 11 hashes.

The artifact comparison supports a focused next check by the main agent: compare sidecar/source revisions and name-to-function identity publication for each caller/callee pair, starting with the exact mismatched `EXTERN` versus target `PUBLIC` labels above. This is a lead, not a diagnosis or implementation recommendation.

## Problems and Resolutions

- The pair root is a workspace container rather than the Git checkout; the backend repository is its `re/` child. Subsequent inspection is scoped to that checkout and its paired `re-vscode/` frontend checkout.
- `C:\RE\projects\test_analyzers_integration` and `C:\RE\projects\gta5` from named frontend scripts were not present. Corrected the proposed project list to the six persisted directories whose markers/manifests were actually read.
- The first search for an ASM tree under `C:\RE\projects\test_analyzers_integration` failed because that project directory does not exist. Retried against the existing temp MASM migration root identified by the authoritative linker log, and found the relevant sidecars there.
- The current MASM build transcript records a failed link, while the older implementation report describes a successful pre-alias-removal build. Kept those milestones explicitly separate to avoid presenting stale success as current validation.

## Validation

- Read-only inspection of paired workspace metadata, migration package scripts, `launch-real-extension.mjs`, `migration-launch.mjs`, `real-project-directory.mjs`, and `prepare-migration-workspace.mjs` established script arguments, empty/new destination behavior, default archive, and existing-project reuse behavior.
- Read-only checks confirmed six persisted migration project roots and their marker/manifest/wrapper paths; inspected all six project markers and manifests. Confirmed `test_analyzers_integration` and `gta5` package-helper directories are absent, while no-PDB and courier-shift destinations are present.
- Read-only inspection of `runtime/rpc/API.md`, [migration materialization report](2026-11-07_01-49-00_migration-materialized-source-validation.md), [fixture compile report](2026-11-07_12-21-30_materialized-source-compilation.md), and [decompilation throughput report](2026-11-04_01-23-15_decompilation-and-test-performance.md) verified the documented `taskQueue/startDecompileAll`, progress/run check, and historical 356/356 fixture result.
- Read-only inspection of the retained MASM manifest, 11 caller/target sidecars, generated MSBuild project, and `%TEMP%\masm-materialized-build-no-alternatename.log` corroborated the manifest selection, exact target identities/alternate `PUBLIC` names, final `LNK1120: 59`, and absent linked EXE.
- `git diff --check` — passed for the tracked diff; Git emitted only LF-to-CRLF notices on concurrently modified files. The new untracked execution report was separately reviewed with the file reader.
- No profile, RPC call, build, test, or project-data mutation was performed. Only this execution report was created by this task. Initial status contained the two pre-existing untracked reports `2026-11-23_16-42-08_document_migration_link_errors.md` and `2026-11-23_17-09-03_fix_migration_masm_link.md`; they were preserved. At final status, additional concurrent changes were present in `runtime/rpc/README.md`, `runtime/rpc/backend_source_rpc_masm.cppm`, `runtime/rpc/tests/integration/backend_service_source_artifact_tests.cppm`, `services/source_materialization/src/masm/README.md`, `services/source_materialization/src/masm/masm_materialization.cppm`, `services/source_materialization/src/masm/msvc_name_mangler.cppm`, and `services/source_materialization/tests/masm/masm_materialization_tests.cppm`; plus the sibling reports `2026-11-23_17-09-29_investigate_data_link_symbols.md` and `2026-11-23_17-09-29_msvc-mangler-encodings.md`. None was changed by this investigation.

## Performance and Process Reflection

- Total wall-clock duration was about 19 minutes 27 seconds (17:09:46–17:29:13 UTC). Repository/artifact investigation and report writing/review account for the elapsed time; profile/RPC/build/test waiting time was zero because those actions were explicitly out of scope. The phase split is estimated from report/tool checkpoints, not a separate stopwatch.
- Builds: zero runs. Tests: zero runs. Profile launches: zero. `rpc-agent` RPC requests: zero. The focused evidence review used existing sidecars and logs rather than repeating the approximately 190-second historical compile/link command.
- Read-only search/read commands were each used once except the invalid temp project-root glob, which was replaced by the valid retained temp path; no expensive check was retried. The final checkout status showed concurrent MASM source, test, and README edits by the main/sibling work; no file conflict, rebase, or duplicate implementation occurred, and this task did not touch those files.
- Tooling retries: `Get-Date -AsUTC` was unsupported in Windows PowerShell 5.1; `[DateTime]::UtcNow` succeeded immediately. An initial Git status ran one directory above the backend checkout and failed immediately; reran from `re/`. One nonexistent project-root grep/read attempt failed before project scope was corrected. No data changed as a result.
- The fastest path was to start with the immediately preceding task reports and then validate their path claims against the paired scripts and retained artifacts. For a similar investigation, apply the paired checkout's `re/` layout before the first Git/path check and scope searches to a confirmed project root to avoid these short retries.

## Final Outcome

- Completed the read-only report for existing migration roots, launcher flags, decompile-all RPC workflow, exact MASM project/manifest/build invocation, and all 11 hash-to-target/actual-public mismatches. The final post-alias-removal build evidence is a link failure with 59 unresolved externals; the 11 hashed names each point to a target function whose retained `PUBLIC` alias differs from the requester's expected hash. A full root cause remains unverified.
- No launch, implementation change, RPC call, rebuild, executable generation, or project-data mutation was performed. The main agent owns live execution and any follow-up diagnosis.
- Concurrent MASM source/test/README edits appeared after the initial clean tracked-file status; they and their sibling reports were left untouched. This task's only created file is this execution report.
