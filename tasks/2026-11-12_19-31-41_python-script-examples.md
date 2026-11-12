# Python Script Examples and Migration Validation — Execution Report

## Task Statement

Continue the ReCode Python RPC client work in the main backend and frontend checkouts. Add more useful example scripts, first verify whether the existing example has detailed English code comments and improve them where needed, and provide any missing high-level API needed to write clean scripts. The examples must demonstrate: (1) enqueueing work in the task queue to decompile every function, (2) grouping methods for each requested engine structure such as `engine::Entity_` using the existing Group Methods RPC operation without errors, and (3) finding `fixture_entry` by name, decompiling only that function, opening its generated function file through a project-relative path such as `recode/functions/...`, counting semicolons, and printing the result. Run the scripts and validate the integrated frontend using `pnpm run dev:extension:migration`.

The user attached a screenshot of `engine.h` showing forward declarations in `namespace engine`: `Assert_`, `Entity_`, `Ped_`, `Player_`, `ScriptAsset_`, `TextureAsset_`, and `Vehicle_`. The grouping example should try those structures and complete without RPC errors.

## Execution Timeline

- 2026-11-12 19:31 UTC — Confirmed both main checkouts were on `main`; the backend had a pre-existing untracked task report. Started review of the Python client API and frontend example bootstrap.
- 2026-11-12 19:36 UTC — Added exact indexed function/type lookup, per-function decompilation/source waits, structure grouping, and safe project-relative paths; added four commented project examples and non-overwriting project installation.
- 2026-11-12 19:39 UTC — Focused Python and frontend tests passed. First dev profile launch succeeded and created an automatically migrated fixture project.
- 2026-11-12 19:42 UTC — Runtime examples exposed a stale-client packaging cache; corrected the staging order so cached dependencies can never replace the current `recode_rpc_client` source.
- 2026-11-12 19:46 UTC — Runtime validation exposed an explicitly serialized `pageCategory: null`; omitted unset fields and used the type subtype for continuation cursors. Grouping and per-function decompilation then ran without RPC errors.
- 2026-11-12 19:50 UTC — Full Python unit suite, static checks, and contract checks passed. The first final migration-profile retry failed because the previous profile still held the backend executable/DLL open.
- 2026-11-12 19:53 UTC — Closed only the verified isolated development-host process tree, rebuilt, and successfully relaunched `pnpm run dev:extension:migration`.
- 2026-11-12 19:55 UTC — Ran all four examples through the final staged runner against the final migration instance and recorded task-queue completion and limitations.

## Implementation Details

- Added `FunctionCollection.find_one()` and `TypeCollection.find_one()` backed by bounded exact filtering over indexed search pages. A distinct `EntityNotFoundError` lets examples skip absent forward-only declarations without hiding search failures. See [functions.py](../runtime/rpc/python/src/recode_rpc_client/resources/functions.py), [types.py](../runtime/rpc/python/src/recode_rpc_client/resources/types.py), and [_search.py](../runtime/rpc/python/src/recode_rpc_client/resources/_search.py).
- Added `Function.decompile(wait=...)`, `Function.wait_for_source()`, and cached `Function.source_files` access. Added `ProjectSnapshot.path()` to resolve project-relative paths while rejecting absolute paths, parent traversal, and symlinks escaping the project root. See [project.py](../runtime/rpc/python/src/recode_rpc_client/resources/project.py).
- Added typed `DataType.group_methods()` and public `StructureMethodsResult` over the existing `source/collectStructureMethods` RPC. `client.tasks.start_decompile_all()` already existed and remains the high-level queue API.
- Replaced the inline single-example bootstrap with packaged Python example files. The extension copies missing files into `recode/scripts/example` only; it preserves existing project scripts. See [pythonProjectExamples.ts](../../re-vscode/extension/src/pythonProjectExamples.ts) and the [example scripts](../../re-vscode/extension/python/examples).
- The examples now cover packet-header creation with explanatory comments, queueing project-wide decompilation, grouping the requested engine structures, and decompiling only `fixture_entry` before reading the generated source using a relative project path and counting `;`.
- Fixed [package-python-runtime.mjs](../../re-vscode/tools/package-python-runtime.mjs) so the cache supplies third-party dependencies only; every staging pass overlays the current public client package from the backend checkout. Documented the new conveniences in the [quickstart](../runtime/rpc/python/docs/quickstart.md), [README](../runtime/rpc/python/README.md), and [changelog](../runtime/rpc/python/CHANGELOG.md).

## Problems and Resolutions

- A direct first runner invocation omitted `PYTHONPATH`, unlike the VS Code task, and failed to import `recode_rpc_client`. Re-running with the exact vendor path configured by the extension succeeded.
- A preliminary `py -3.12 -m ruff check ...` failed because Ruff is installed in the package's `.venv`, not the machine-global interpreter; all later lint/format commands used `.venv\Scripts\python.exe`. A separate import smoke command put only the vendor root on `sys.path` and consequently missed `httpx` under `vendor/cp312`; the actual runner adds that interpreter-specific path and live scripts then imported successfully.
- The first cache-backed runner invocation used an old cached `recode_rpc_client`, causing `TypeCollection.find_one` to be missing. The packager had copied dependencies after the current client and overwrote it. It now removes/replaces the cached client with the current backend source after dependency-cache restore.
- The first real grouping call failed because Pydantic serialized explicitly passed `pageCategory=None`, which the backend rejects. Search requests now leave optional fields unset, and continuation uses the valid subtype (`struct`/`internal`). Subsequent live grouping calls succeeded.
- `engine::Assert_` is present as a forward declaration in the screenshot but has no saved struct descriptor in the migrated fixture. Since the RPC requires a stable `typeId`, the script reports that descriptor as skipped and continues with all other structures. The six available structures group without RPC errors.
- Full `ruff format --check src tests` reports the pre-existing generated `_generated.py` formatting style; the generated file is excluded from manual formatting and contract generation is current. A first Pyright run also caught an optional cursor dereference in a new test; the test was corrected, and Pyright then passed.
- A frontend `git diff --check` found one extra blank line left after moving the example bootstrap; removed it and the final check passed.
- One final migration-profile attempt was blocked because the earlier development session still held `recode-backend.exe` and a DLL. Confirmed the exact isolated profile process tree and stopped it; the next migration-profile build and launch passed.
- The project-wide task completed its 356/356 function progress, but its run result was `all_internal_functions_sources_partial`: four `regenerate_source_file` tasks reported missing durable artifacts for `FUN_14000B400` and `FUN_14000B420`. The example correctly starts the durable queue; these backend source-publication failures are independent of the script/API changes.

## Validation

- Python package: `.venv\Scripts\python.exe -m pytest` — 22 passed in 0.56 seconds.
- Python static checks: `.venv\Scripts\python.exe -m ruff check src tests` — passed; `.venv\Scripts\python.exe -m pyright` — 0 errors; targeted `ruff format --check` over all changed Python files — passed.
- Contract checks: `.venv\Scripts\python.exe tools\generate_contract.py --check` — 133 methods / 554 DTOs current; `pnpm --filter @recode/contracts python:check` — 133 methods / 5 notifications current.
- Frontend test: `pnpm exec tsx --test tests/pythonProjectExamples.test.ts` — passed; `pnpm run typecheck` — passed; `git diff --check` passed in both main checkouts.
- Integrated profile: final `pnpm run dev:extension:migration` completed in 15.6 seconds, rebuilt the frontend/backend, reused cached Python dependencies, staged current Python examples/client, and opened the migration Extension Development Host.
- Executed the final staged runner against the migration instance: `create_packet_header.py` printed `Created PacketHeader: 3 fields`; `decompile_all_functions.py` started the durable task, which reached 356/356; `group_engine_methods.py` grouped Entity (6), Ped (6), Player (5), ScriptAsset (4), TextureAsset (3), and Vehicle (5), with no RPC errors; `decompile_fixture_entry_and_count_semicolons.py` decompiled 3,381 source characters and printed `recode/functions/FUN_140001C30/FUN_140001C30.cpp: 56 semicolons`.
- The group script logged `Assert_` as unavailable because its descriptor is absent. Group results report `index coverage=unknown`; this is surfaced in output rather than presented as complete coverage.

## Performance and Process Reflection

- Total wall-clock duration was about 24 minutes (19:31–19:55 UTC). Roughly 8 minutes went to API/runtime investigation, 8 minutes to implementation and examples, under 1 minute to test/build execution, and the remainder to live RPC diagnosis and retries. The long integrated profile launches took 16.6 seconds (initial successful launch), 7.2 seconds (failed build due to file locks), and 15.6 seconds (successful final launch).
- The first formatting/static-check batch took about 6.6 seconds and found the generated-file formatting mismatch plus one optional-cursor typing issue; a later focused batch passed in 6.3 seconds. Python unit tests took 1.9 seconds initially and 0.56 seconds for the final full run. The extension focused test/typecheck batch took about 3.6 seconds. These were run once per meaningful milestone, not after each edit.
- Runtime checks caught two real integration issues quickly: stale cached package contents and an invalid null paging field. Direct execution initially required an explicit `PYTHONPATH`, which the normal VS Code runner sets automatically.
- Failed setup/validation commands were limited to the missing global Ruff module, the two incomplete manual-import invocations, one stale package/API run, one invalid search-page request, the generated-model format check, one Pyright nullable-cursor finding, one frontend trailing-blank-line check, and one backend build blocked by the still-open dev profile. All product issues were corrected or, for the generated model, validated using targeted formatting without reformatting generated code.
- No parallel agents or worktree conflicts occurred. Work stayed in the main paired checkouts. A future improvement would be a packaging integration test that imports the freshly staged client after a cache restore and asserts the expected high-level methods exist, preventing stale-client cache regressions before launch.

## Final Outcome

- Four user-owned, commented project examples are packaged and copied without overwriting existing files. The API now supports the exact lookup, one-function decompilation/source wait, structure grouping, and safe relative project path operations used by those examples.
- All four scripts ran successfully through the staged runner on the final migration profile. Grouping completed for all six saved engine structures; `Assert_` cannot be grouped because the fixture has no matching type descriptor.
- The decompile-all coordinator ran through all 356 eligible functions, but source-file regeneration ended partial for four files referencing two missing durable artifacts. No changes were made to backend queue/decompiler behavior because the requested script's job is to enqueue the existing task and expose its outcome.
