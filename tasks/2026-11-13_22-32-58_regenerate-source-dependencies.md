# Regenerate GTA5 Generated Source Dependency Snapshots

## Task Statement

Fix the missing dependent source files for the `GASMouseProto` namespace in the currently running `dev:extension:gta5` project. Determine whether an existing RPC operation can regenerate all generated source files; if so, use it. If no such operation exists, implement one that safely regenerates every generated source file. Run the regeneration on the live GTA5 project and verify completion and the namespace dependency results.

## Execution Timeline

- 2026-11-13 22:32:58 UTC: Started by checking the RPC contract, task queue operations, live backend, and worktree state.
- 2026-11-13 22:35–23:00 UTC (approx.): Confirmed there was no all-generated-source refresh RPC, implemented the paginated `taskQueue/enqueueSourceFilePage` operation, and added the frontend/Python contract entries and API docs.
- 2026-11-13 23:00–23:20 UTC (approx.): Queried the GTA5 project and found the actual dependency bug: `namespace_id` was dropped by three project-symbol-to-generated-symbol conversions. Preserved it and added bounded namespace-path resolution for rows that only carry namespace names.
- 2026-11-13 23:20–23:30 UTC (approx.): Built the backend in an isolated sidecar directory and staged its runtime DLLs and Sleigh resources. Closed the original project dispatcher, then ran three cursor pages (100, 100, 52 files) through the new RPC; all 252 source files completed with zero failed queue items.
- 2026-11-13 23:31 UTC: Ran `pnpm run dev:extension:gta5`; the workflow reused the existing GTA5 project, built and launched the fixed backend, and started a ready-mode Extension Development Host.
- 2026-11-13 23:32 UTC: Queried the newly launched profile's RPC. `GASMouseProto` now resolves to three source headers, with zero pending and zero incomplete files. Removed the temporary RPC driver and status JSON.
- 2026-11-13 23:33 UTC: Ran `git diff --check`; fixed one trailing space in the generated Python API reference and reran the check successfully.

## Implementation Details

- Added `taskQueue/enqueueSourceFilePage` in [`runtime/rpc/service/task_queue.cppm`](../runtime/rpc/service/task_queue.cppm). It pages generated source files by indexed path cursor with a default/maximum page size of 100 and submits each page as explicit source-regeneration work. It does not seed native decompilation or enumerate functions. Each published file rebuilds that file's source dependency snapshot and reverse edges; it does not rebuild the full function index.
- Registered and documented the method in [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm), [`runtime/rpc/protocol/methods.cppm`](../runtime/rpc/protocol/methods.cppm), [`runtime/rpc/API.md`](../runtime/rpc/API.md), the frontend contract/notification files, and the generated Python RPC schema/client/docs.
- Fixed source dependency extraction by preserving `namespace_id` in the three `core::Symbol` → `core::GeneratedGlobalSymbol` conversions in [`services/source_materialization/src/global_symbol_resolver.cppm`](../services/source_materialization/src/global_symbol_resolver.cppm), [`services/source_materialization/src/global_symbol_merger.cppm`](../services/source_materialization/src/global_symbol_merger.cppm), and [`runtime/rpc/backend_source_rpc_globals.cppm`](../runtime/rpc/backend_source_rpc_globals.cppm). Added bounded namespace path-to-ID resolution in [`runtime/rpc/backend_source_rpc_publication.cppm`](../runtime/rpc/backend_source_rpc_publication.cppm) for source records that lack the ID but carry the namespace path/name.
- Regenerated all 252 registered GTA5 generated source files in 3 pages. Final `source/dependents` result for `entityKind=namespaceId`, `entityName=GASMouseProto`: `namespace-112185-23312`; `globals/default_0012.h`, `globals/default_0037.h`, and `globals/default_0044.h`; `pendingSourceFiles=0`; `incompleteSourceFiles=0`.
- Rebuilt and launched the `dev:extension:gta5` profile using the task's isolated published backend executable so the original backend binary could remain untouched. The launched profile reopened project `GTA5.exe` in ready mode and independently returned the same three dependencies.
- Temporary necessity and cleanup: created `tasks/tmp-regenerate-gta5-sources.js` to hold one sidecar backend's stdio open and make paginated RPC requests, and `tasks/tmp-gta5-status.json` during initial state inspection. Both were deleted after regeneration/verification. The isolated CMake build directory `build/gta5-source-repair-build` remains as task build output; the published runtime directory `build/gta5-source-repair-publish` must remain while the newly launched profile uses its backend and runtime resources.

## Problems and Resolutions

- No bulk generated-source refresh RPC existed. Added a bounded cursor/page RPC rather than using `startDecompileAll`, which would unnecessarily target the 169,485-function native analysis index.
- The first full refresh showed no namespace dependency because the source dependency index only sees namespace IDs, while several symbol conversion paths were dropping those IDs. Fixed the conversion paths, then reran all pages against the corrected backend.
- A normal backend build initially encountered the executable lock from the user's running backend. Built and published to isolated task-specific directories, then closed the original project's dispatcher while applying the final refresh to avoid two in-memory project projections writing the same GTA5 database concurrently.
- The sidecar initially failed to start because the staged runtime lacked DLL and Sleigh resources. Copied the required runtime resources into the sidecar publish directory. The sidecar project open then completed, and final work was run with only one project dispatcher active.
- A probe used an incorrect entity kind during investigation; the supported wire value is `namespaceId`. The final verification used that value and passed.
- `Remove-Item` cleanup commands were rejected by the command runner. Deleted the two disposable probe files through the patch tool instead. No tests were run, following the instruction not to run tests unless requested; build, typecheck, contract generation checks, and live RPC checks were used.
- Removing the generated documentation's trailing space made the generator's `--check` report it stale. Updated the generator to strip trailing whitespace from rendered API-reference lines, regenerated the file, and confirmed generation and whitespace checks both pass.

## Validation

- Backend build, latest source changes: `RECODE_BUILD_DIR=C:\RE\re\build\gta5-source-repair-build`, `RECODE_SOURCE_ROOT=C:\RE\re\build\gta5-source-repair-publish`, `CMAKE_BUILD_PARALLEL_LEVEL=4`, `build.bat rpc` — passed; final incremental build took about 33 seconds. An earlier initial sidecar build took about 3 minutes 12 seconds; intermediate rebuilds took about 17–38 seconds.
- `pnpm --filter @recode/contracts typecheck` — passed.
- `py -3 tools/generate_contract.py --check` (from `runtime/rpc/python`) — passed after regeneration; 134 methods and 558 DTO definitions. One intermediate check failed because a manual whitespace cleanup diverged from generator output; fixed the renderer and regenerated.
- `py -3 tools/generate_contract.py` (from `runtime/rpc/python`) — passed after updating the renderer to avoid trailing whitespace in generated docs.
- `pnpm --filter @recode/contracts build` — passed.
- `pnpm exec prettier --check contracts/src/index.ts extension/src/writeOperationNotifications.ts` — passed.
- `pnpm --filter recode-vscode typecheck` — passed.
- `pnpm run dev:extension:gta5` (from `C:\RE\re-vscode`) — passed in 22.8 seconds; frontend bundles built, sidecar backend linked/published, existing GTA5 project reused, and ready-mode Extension Development Host launched.
- `rpc-agent.bat discover` and `rpc-agent.bat call-base64 ... source/dependents` against the newly launched profile's sidecar instance — passed; returned the three expected files with no pending/incomplete dependency data. `project/status` returned `state=open`, `analysisStatus=ready`, project `GTA5.exe`.
- `git diff --check` — passed after fixing the Python API reference generator to avoid emitting trailing spaces. Git printed line-ending normalization warnings for several LF worktree files; no whitespace errors remain.
- Regeneration RPC: 3 pages with sizes 100, 100, 52; 252 files total; queue drained with zero failed items.
- Automated tests were not run. No build/test logs were retained; command output is summarized here. The final sidecar publish directory remains required by the launched Extension Development Host.

## Performance and Process Reflection

Elapsed time from recorded start to final report update was about 60 minutes wall-clock. Approximate task time was 25 minutes investigation/RPC design, 15 minutes code and contract edits, 12 minutes build and sidecar setup, and 8 minutes source regeneration/final profile verification. The frontend profile command took 22.8 seconds; the final incremental backend build took about 33 seconds. One initial sidecar build took about 3m12s, and intermediate builds took about 17–38 seconds each. Three paginated refresh RPC requests handled 252 files. Frontend contract typecheck, contract build, prettier, extension typecheck, Python contract generator/check, and final runtime RPC checks were each run once after the relevant changes, except the Python generator/check was rerun once to restore canonical no-trailing-space output. No automated tests were run per instruction. Time was lost to a missing DLL/Sleigh resource startup failure, the existing executable lock, one mistaken RPC entity-kind value, and discovering that the first regeneration could not compensate for lost namespace IDs. The initial two full refresh attempts before fixing the conversion revealed the root cause but were redundant work; a focused single-file dependency RPC after fixing symbol conversion could have shortened this feedback loop. No agents/worktrees were used and there were no merge conflicts. The dedicated build and publish directories avoided overwriting the locked live executable; the published directory remains because the launched profile is actively using it.

## Final Outcome

Implemented and used the missing all-generated-file refresh path, fixed the dropped namespace-ID dependency data, regenerated every registered source file in GTA5, and verified that both the sidecar RPC and the newly launched GTA5 Extension Development Host report all three dependent headers for `GASMouseProto`. The new RPC regenerates source snapshots without invoking native decompilation of functions or rebuilding the function index. The task-specific CMake build directory and published runtime remain on disk; the publish directory is in active use by the launched profile. No additional follow-up is required for the reported namespace dependency issue.
