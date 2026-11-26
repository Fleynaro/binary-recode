# Migration Validation Workflow Preparation

## Task Statement
Prepare a reliable, bounded migration-profile validation workflow. Determine whether the `dev:extension:migration` profile is appropriate to launch, identify the real migration workspace and backend RPC methods, determine how to decompile every function through `rpc-agent`, and assemble generated `.asm` files using `materialized_sources.json.in`. Read the repository rules, including telemetry and TRACE requirements, and do not use Computer Use. Do not run a backend build or launch any command that builds the backend before coordinating with the user, and do not make project implementation changes. If a suitable profile already exists, inspect it read-only. Prepare any workflow scripts in the approved temporary directory as needed, report exact commands, and coordinate before post-change execution. Determine the staged imported target size to avoid unbounded storage.

## Execution Timeline
- 12:28:46Z: Started the scoped workflow-preparation task. Initial `git status --short --branch` showed the `main` branch aligned with `origin/main` plus the concurrently created parent-task report. C: reported about 27.0 GB free.
- 12:29Z: Confirmed the parent task report is separate and notified the coordinator that migration-profile launch invokes an integrated build path and will not run without explicit coordination.
- 12:30Z: Read `runtime/rpc/API.md`, `runtime/rpc/AGENTS.md`, and `docs/OBSERVABILITY.md`; ran `scripts/show_project_paths.bat` and `rpc-agent.bat discover`. Discovery found a live backend at `C:\RE\re\build\recode-backend.exe` (PID 53100).
- 12:31Z: Read the active VS Code process ancestry and its project marker. Identified the existing migration workspace at `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-jI8Ie3`, imported GZF, generated manifest, and current staged target size without calling project RPCs.
- 12:33Z: Inspected the frontend package script, launcher, generated-source template, CMake source selector, SDK build wrapper, and observability configuration. Confirmed `dev:extension:migration` has no skip-backend-build option; documented the direct no-build launcher and selected-MASM manifest workflow.
- 12:35Z: Checked the local TRACE files and searched Loki/Tempo for the active backend startup record. The files request TRACE, but no recent backend logs/traces or startup-source record were available, so no `rpc-agent call` was issued under the RPC telemetry rule.
- 12:37Z: Completed report and read-only worktree review. No profile launch, RPC, manifest mutation, decompilation coordinator, build, or project implementation change was performed by this task.

## Implementation Details
- No project implementation changes are authorized, and no workflow script was needed: the repository already provides `rpc-agent.bat`, the durable project-wide decompilation coordinator, the generated manifest, and a materialized-source build wrapper.
- Paired checkout discovery (`scripts/show_project_paths.bat`) reported backend `C:\RE\re` and frontend `C:\RE\re-vscode`. The package entry in frontend [`package.json`](../../re-vscode/package.json#L53) expands to `pnpm build:frontend && pnpm build:real-backend && node tools/package-extension.mjs --prepare-only --real-backend && node tools/launch-real-extension.mjs --migration`; it always builds the shared backend and has no skip-build flag.
- Read-only process ancestry identified the currently open real migration host and workspace `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-jI8Ie3`. Its [project marker](<C:/Users/Fleynaro/AppData/Local/Temp/re-real-migration-jI8Ie3/.recode/project.json>) records project `migration-project-173936788471600`, architecture `x86:LE:64:default`, source `C:/RE/re/tests/data/test_analyzers_integration.exe.gzf`, and staged binary `.../.recode/runtime/test_analyzers_integration.exe`. That staged PE is **96,768 bytes**; the bundled source archive is **1,396,560 bytes**. No additional staging was performed. Nine section-level `.asm` files already existed under `recode/asm/` at inspection time; per-function MASM completeness was not checked because the live task queue was not queried.
- The current generated [manifest](<C:/Users/Fleynaro/AppData/Local/Temp/re-real-migration-jI8Ie3/recode/build/materialized_sources.json>) is `mode: all`, `includeAllHeaders: true`, `pathRules: []`. This is not an assembly selection: [`materialized_sources.json.in`](../sdk/patch/materialized_sources.json.in) is a default template, and [`recode_materialized_sources.cmake`](../sdk/patch/recode_materialized_sources.cmake#L158) intentionally excludes `.asm` unless selected by rules. Do not change the checked-in template for this validation-only task. After coordination, use the generated project's `recode/build/materialized_sources.json` with this selection; the `functions.asm` aggregate needs its own exact path rule because the CMake selector treats `functions.asm` separately from the `functions/` directory:

  ```json
  {
    "mode": "selected",
    "includeAllHeaders": false,
    "pathRules": [
      { "path": "asm", "extensions": [".asm"], "action": "include" },
      { "path": "functions", "extensions": [".asm"], "action": "include" },
      { "path": "functions.asm", "extensions": [".asm"], "action": "include" },
      { "path": "classes", "extensions": [".asm"], "action": "include" },
      { "path": "globals", "extensions": [".asm"], "action": "include" },
      { "path": "types", "extensions": [".asm"], "action": "include" }
    ]
  }
  ```

  This selects assembly sidecars without selecting generated `.h` or `.cpp`; the build wrapper stages `recode/asm/recode_materialized_entry.asm` as required.
- A no-backend-build launcher exists in frontend [`launch-real-extension.mjs`](../../re-vscode/tools/launch-real-extension.mjs): `node tools/launch-real-extension.mjs --migration --project-dir "C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-jI8Ie3"`. Its [existing-project branch](../../re-vscode/tools/launch-real-extension.mjs#L46) changes a valid marked project to ready/open mode instead of reimporting it. It does not compile the backend, but it launches a host and must not run until coordinated. The existing profile was already live during initial inspection, so no additional host was launched.
- The documented bounded RPC sequence, to run only after TRACE/startup provenance is confirmed and post-change execution is authorized, is:

  ```bat
  runtime\rpc\rpc-agent.bat discover
  runtime\rpc\rpc-agent.bat call <instanceId> project/status "{}"
  runtime\rpc\rpc-agent.bat call <instanceId> taskQueue/status "{}"
  runtime\rpc\rpc-agent.bat call <instanceId> taskQueue/startDecompileAll "{}"
  runtime\rpc\rpc-agent.bat call <instanceId> taskQueue/status "{}"
  ```

  Select the live instance whose worktree is `C:\RE\re`. `taskQueue/startDecompileAll` is the appropriate all-functions API: it pages indexed body-backed internal functions and returns a stable task ID; `taskQueue/status` exposes the index/backfill barrier, eligible/missing artifacts, coordinator progress, and terminal counts. Verify the exact returned task with `taskQueue/runs` using the returned ID (encode the JSON with `call-base64` to avoid `cmd.exe` quoting errors):

  ```powershell
  $runParams = @{ taskId = '<taskId>'; limit = 1 } | ConvertTo-Json -Compress
  $runBase64 = [Convert]::ToBase64String([Text.Encoding]::UTF8.GetBytes($runParams))
  runtime\rpc\rpc-agent.bat call-base64 <instanceId> taskQueue/runs $runBase64
  ```

  This means every eligible internal/body-backed function; imported/external functions are not native decompilation targets. `decompiler/get` is for a selected function and returns `queued` when its durable artifact is not ready, so it is not a reliable project-wide substitute.
- `taskQueue/status`/`taskQueue/list` document the decompilation queue, not the separate `masm_generation` lane. After authorization, confirm MASM generation is quiescent before configuring CMake; the prior validation workflow verified that lane from the project's runtime SQLite task sidecar in read-only mode. CMake's configure summary is the authoritative selected `.asm` count. The exact build command is `cmd.exe /d /c build_materialized_sources.bat` with working directory `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-jI8Ie3\recode\build`; the generated wrapper configures the separate `.cmake-readonly-sources` tree and builds `ReCodeMaterializedSources` in Release with four parallel jobs. It was not run.
- The worktree had concurrent source/report changes from the parent and sibling tasks at final check; none was edited by this workflow-preparation task.

## Problems and Resolutions
- Initial attempt to obtain UTC time using PowerShell `Get-Date -AsUTC` failed because the installed Windows PowerShell 5.1 does not support that parameter. Used `[DateTime]::UtcNow` instead. No project impact.
- An initial read used the wrong observability path (`observability/docs/OBSERVABILITY.md`); the repository document is `docs/OBSERVABILITY.md`, which was then read successfully.
- `rpc-agent discover` found the live backend and process ancestry proved its host owns `C:\RE\re\build\recode-backend.exe` (PID 53100) and the migration workspace. The existing process therefore held the shared output at inspection time. The package profile command rebuilds that backend; the no-build direct launcher was identified but deliberately not run.
- The backend and build `.env` both contain `RECODE_LOG_LEVEL=TRACE` and TRACE overrides including `decompiler=TRACE`, but the required startup record (`recode.telemetry.global_level_source` / component source) could not be verified. Loki stats for `{service_name="recode-backend"}` over the last hour returned zero streams/chunks/entries/bytes, Tempo had no trace matching PID 53100 in the checked interval, and the active Extension Host's ReCode output log did not include the backend telemetry startup record. Since process environment takes precedence over `.env`, config-file presence alone does not prove the active process's effective source. Per `AGENTS.md`, no backend-behavior RPC call was made.
- The checked-in `.in` manifest defaults to `mode=all`, while CMake explicitly excludes `.asm` in that mode. Resolved by documenting a generated-workspace-only `selected` manifest rather than modifying the checked-in template or implementation.
- No profile/build/test command failed because none was run. Two read/search attempts failed immediately: unsupported `Get-Date -AsUTC` and the incorrect observability path; both were corrected. A focused grep of the VS Code ReCode output log found no startup telemetry record, confirmed by reading that log and the empty Grafana query results.

## Validation
- `scripts\show_project_paths.bat` — passed; reported `C:\RE\re` and `C:\RE\re-vscode`.
- `runtime\rpc\rpc-agent.bat discover` — passed read-only discovery; one live instance `op_b1661767f9c217bc384184f8a88bdb1a`, PID 53100, worktree `C:\RE\re`. No `rpc-agent call` was made because effective TRACE startup provenance was not visible.
- Read-only `Get-CimInstance Win32_Process` ancestry — confirmed the backend executable and active VS Code host command line targeting `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-jI8Ie3`.
- Read-only `project.json` and generated manifest reads — confirmed the migrated GZF fixture, staged-binary path, analysis-complete marker, project identity, default manifest mode, and 9 section `.asm` files. `Get-Item` measured the staged executable at 96,768 bytes and the source `.gzf` at 1,396,560 bytes.
- Static repository checks — read `runtime/rpc/API.md`, `runtime/rpc/AGENTS.md`, `docs/OBSERVABILITY.md`, frontend `package.json`, `tools/launch-real-extension.mjs`, `tools/real-backend.mjs`, `tools/build-real-backend.mjs`, `sdk/patch/materialized_sources.json.in`, `sdk/patch/recode_materialized_sources.cmake`, `sdk/patch/build_materialized_sources.bat.in`, and `sdk/patch/README.md` to establish the profile/build boundary, RPC flow, and selected-ASM contract.
- Telemetry checks — root and `build` `.env` specify global TRACE and `decompiler=TRACE`; Loki query stats for backend service over the last hour showed no chunks; Tempo query for backend PID 53100 returned no traces. Therefore no backend status or decompilation RPC was issued.
- `git status --short --branch` initially showed `main...origin/main` plus the parent's untracked report. Final `git status --short` showed concurrent parent/sibling edits plus their reports and this report; those files were left untouched. No build, test, formatter, implementation edit, generated manifest edit, or profile launch was run by this task.

## Performance and Process Reflection
- Total wall-clock duration: approximately 8 minutes 25 seconds (12:28:46Z–12:37:10Z). Investigation and workflow tracing used the full interval; report edits/review took approximately 1 minute. No test/build/profile command ran, so build/test wait time was zero.
- Commands/checks were run once unless noted: one paired-path check, one RPC discovery, one process ancestry inspection, two metadata size checks, one package/launcher/static manifest inspection, one Loki stats query and one Tempo search. No full or focused test was applicable to this preparation-only scope.
- Failed tooling attempts: `Get-Date -AsUTC` was unsupported by Windows PowerShell 5.1 and took less than one second; the replacement `[DateTime]::UtcNow` succeeded. One wrong observability file path failed immediately and was corrected. Searching the active extension output for the backend telemetry startup source returned no match; the extension log and Grafana/Tempo checks did not provide the required record.
- No new worktree or agent process was started by this child. The parent and sibling sessions made concurrent MASM source/report changes in the shared checkout; none overlapped this report or was changed here. No retry, environment setup, build lock release, or duplicate migration was performed by this task.
- A similar workflow would be faster by checking the current profile owner and startup record before tracing launch paths, then stopping investigation at the documented no-build boundary if user authorization is still pending. Reusing the existing migration project avoids staging another archive; its executable input is only 96,768 bytes.

## Final Outcome
- Completed workflow preparation only. Identified the real migration project and staged input size, confirmed the documented bounded all-functions RPC coordinator, determined the current template excludes MASM, and prepared the generated-project `.asm`-only manifest and build command.
- No project implementation or generated project data was changed. No RPC call, all-functions run, `.asm` compilation, backend build, or new migration-profile launch was performed. The existing migration host was inspected read-only via process ancestry, marker, manifest, source files, and Extension Host log.
- Post-change execution remains deferred pending user coordination. Before live RPC, confirm the backend startup telemetry record reports TRACE configuration source; before rebuilding the shared backend, close/coordinate the profile that owns its executable. The full dev profile script always builds the backend; the direct launcher avoids that build but still starts a host and reuses an existing project only when passed its project directory.
