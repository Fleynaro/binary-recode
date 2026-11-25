# DLL Import and Export Materialization

## Task Statement

Implement end-to-end DLL import/export materialization so recovered projects compile through `recode/build/materialized_sources.json`. Remove the generated `imported_api`, `imported_api_module`, and `imported_api_string` built-ins and their function-pointer initializer logic. Materialize imported functions as non-inline `__declspec(dllimport)` declarations grouped under one `extern "C"` block per DLL. Exclude `__imp_*` globals from generated `.h` and `.cpp` files. Move DLL function headers from `recode/types/libs` to `recode/libs`, and add a small pure C++ module under `services/source_materialization/src/cpp` to render per-library `.def` files from imported-function data supplied by the runtime after migration/analysis. Generate `LIBRARY`/`EXPORTS` files beside the headers, add MSVC import-library generation to the materialized-source CMake project, and link those libraries into the recovered executable.

Also fix imported-function navigation: clicking an imported address or import global in the listing, or selecting an imported function in Global Search, should open its declaration in `recode/libs/<dll>.h`. The user-provided screenshot showed the Global Search `KERNEL32_DLL::LocalAlloc` import at `0x14000C018`, listing operand `__imp_LocalAlloc = 0`, and failures from both Global Search (`declaration.generated_entity_open`) and Code/Data Listing (`Could not open function source`). The task requires the migration profile to be launched and its generated files and contents checked.

## Execution Timeline

- Task start: 2026-11-25 18:10:42 UTC (report filename timestamp; original shell displayed local time UTC+5). Inspected the current source materialization, runtime project catalog, generated-source repository, and materialized-source CMake patch; started the persistent goal.
- Implemented the `recode/libs` path, import-header rendering, `__imp_*` filtering, and removed the generated imported API resolver and pointer initializer path. Added the pure `.def` renderer and unit coverage. Updated module documentation and generated-source path expectations.
- Connected runtime DB imported-function enumeration to the renderer and filesystem publication. Updated project-header finalization to publish the `libs/` headers through the generated-source repository.
- Launched the migration profile repeatedly while bringing the feature together. Inspected actual migrated `kernel32.h`, `user32.h`, `kernel32.def`, and `user32.def`. The first generated-source compile exposed a missing builtin namespace; restored it. A later compile exposed MSVC's rejection of `__declspec(dllimport) [[noreturn]]`; moved `[[noreturn]]` before the import attribute.
- Fixed the CMake `.def` glob after an output audit showed it pointed one directory too deep. Rebuilt the generated project and confirmed both import libraries and the executable were produced.
- Added frontend DLL-header path recognition for listing and Global Search navigation, with a focused path regression test. Ran extension typecheck and the required final migration-profile command.

## Implementation Details

- DLL declaration rendering and builtin cleanup are in [text_builder.cppm](../services/source_materialization/src/cpp/text_builder.cppm). Imported declarations have no inline bodies; library headers use a single C-linkage block. The `__imp_*` name is filtered from generated global declarations and definitions.
- Function-pointer global initialization no longer emits `::re::imported_api<decltype(...)>` in [global_initializer_planner.cppm](../services/source_materialization/src/cpp/global_initializer_planner.cppm). The now-unused imported-library/export payload was removed from [source_materialization_input.cppm](../core/domain/source_materialization_input.cppm) and its runtime caller.
- Added pure `.def` grouping, normalization, sorting, deduplication, and unsafe-name validation in [import_definition_files.cppm](../services/source_materialization/src/cpp/import_definition_files.cppm), registered and tested by [import_definition_files_tests.cppm](../services/source_materialization/tests/import_definition_files_tests.cppm). The runtime enumerates imported functions from the project DB and writes the resulting files under `recode/libs` in [backend_source_rpc_project_catalog.cppm](../runtime/rpc/backend_source_rpc_project_catalog.cppm).
- Updated imported header paths in [generated_source_repository.cppm](../runtime/rpc/service/source/generated_source_repository.cppm). DLL header publication is part of background project-header finalization after migration/analysis.
- Added recursive `libs/*.h` discovery and compilation, `.def`-to-`.lib` generation, target ordering, and import-library linking in [recode_materialized_sources.cmake](../sdk/patch/recode_materialized_sources.cmake). Removed the obsolete `ReCodeImportedApiFixture` and fixture source.
- Updated the VS Code generated-source controller to treat `libs/*.h` as imported declarations in [generatedSource.ts](../../re-vscode/extension/src/generatedSource.ts). This routes function-open actions to the exact mapped declaration and avoids requesting an implementation body for imported functions. The bounded path helper and regression test are in [generatedSourceInventory.ts](../../re-vscode/extension/src/generatedSourceInventory.ts) and [generatedSourceInventory.test.ts](../../re-vscode/extension/tests/generatedSourceInventory.test.ts).
- Updated module READMEs and focused unit expectations. No persisted project-schema change was introduced.

## Problems and Resolutions

- The original broad text scan included task history and was truncated; later scans were scoped to source directories.
- The host PowerShell lacks `Get-Date -AsUTC`; the report timestamp was converted from the provided UTC+5 environment timezone.
- An early generated-source CMake configure failed because a stale target-property block referenced the removed import fixture. Removed the stale block.
- An initial migrated DLL header build failed because an edit had removed `namespace re` from builtin helper declarations. Restored the namespace; backend and materializer rebuilt.
- MSVC rejected the generated `ExitProcess` declaration with C3829 because `[[noreturn]]` followed `__declspec(dllimport)`. Reordered the attributes and confirmed the generated header compiled in the manifest-driven build.
- A generated-project build initially succeeded without import libraries because the `.def` glob used `${RECODE_MATERIALIZED_ROOT}/recode/libs` even though the root already points at `recode/`. Corrected it to `${RECODE_MATERIALIZED_ROOT}/libs` and reran the build; `kernel32.lib` and `user32.lib` appeared and the executable linked.
- `build.bat rpc` first reported access denied because the previous migration backend still held the executable open. Identified and stopped only the ReCode backend in this checkout, then rebuilt successfully.
- The focused materialization test target consistently reports one unrelated existing failure: `MasmDataSectionMaterialization.RendersCStringAndUnicodeDataObjectsAsEscapedCommentsAndSeparateBlocks` expects no `PUBLIC ` directive. The DLL-related tests pass.
- Running all of `generatedSourceInventory.test.ts` exposed a separate existing expectation failure in “does not duplicate a remembered function member owned by a backend header.” The new DLL path test passes in isolation; the failure is not caused by the path helper change.
- A first attempt to redirect the manifest build log used CMD `%TEMP%` syntax in PowerShell and failed before starting the build. Re-ran with PowerShell `Out-File` capture.

## Validation

- `cmd /c "build.bat rpc"` — passed after stopping the stale same-checkout backend process; rebuilt the runtime and backend including imported-header/`.def` integration.
- `cmd /c "build.bat source_materialization --test"` — final run built successfully and ran 487 tests: 486 passed, with only the existing MASM assertion failure described above. Import definition rendering and DLL declaration materialization tests passed.
- `pnpm --filter recode-vscode exec tsx --test --test-name-pattern='recognizes DLL import headers' tests/generatedSourceInventory.test.ts` — passed (1/1).
- `pnpm --filter recode-vscode typecheck` — passed after narrowing the optional declaration path.
- Full `pnpm --filter recode-vscode exec tsx --test tests/generatedSourceInventory.test.ts` — 10 passed, 1 pre-existing inventory expectation failed; recorded above.
- `pnpm run dev:extension:migration` — final run passed. It rebuilt the frontend and backend and launched the migration extension host. In the resulting temporary project, verified `recode/libs/kernel32.h`, `user32.h`, `kernel32.def`, and `user32.def`; `kernel32.h` has one `extern "C"` block and non-inline DLL imports, with `[[noreturn]]` in MSVC-compatible order. The `.def` begins `LIBRARY "kernel32.dll"`, `EXPORTS`, followed by the DB-derived exports. Verified the copied CMake patch searches `${RECODE_MATERIALIZED_ROOT}/libs/*.def` and defines the import-library target.
- `cmd /c build_materialized_sources.bat` in the migrated project — passed against `materialized_sources.json` in `all` mode. It selected 597 files and emitted `ReCodeMaterializedSources.exe`, plus `generated_import_libraries/kernel32.lib` and `user32.lib`. The log contained existing generated-type alignment warnings but no compile/link failure. Log was captured temporarily at `%TEMP%/dll-materialized-final-build.log` and removed after inspection.
- Scanned the final generated source tree for `re::imported_api`, `imported_api_module`, `imported_api_string`, and `__imp_* =` definitions; no generated `.h`/`.cpp` matches. Confirmed `recode/types/libs` is absent. A source scan still finds semantically distinct imported-API signature inference in the decompiler; that analysis logic is unrelated to the removed generated resolver and remains intact.
- `git diff --check` — passed with only the existing LF-to-CRLF warning for a modified runtime test file. The frontend extension build completed as part of the migration profile.

## Performance and Process Reflection

- Total wall-clock duration: approximately 80 minutes from the task start through final migration verification. This includes several migrations and an all-mode generated-source compile.
- Investigation and implementation occupied approximately 25 minutes; backend/materializer builds about 7 minutes; test runs about 2 minutes; migration-profile builds/launches about 2 minutes; the manifest-driven generated tree compile took roughly 4 minutes. Remaining elapsed time was spent inspecting generated artifacts and waiting for long commands to return.
- The focused materialization test command was run repeatedly during iteration; each test execution was under one second, while recompiling changed C++ modules took about 17–50 seconds per run. The runtime RPC build took about 100 seconds after reconfiguration. The frontend migration profile took about 20 seconds to build/launch, with a further ~30-second asynchronous materialization wait.
- The all-mode manifest build was attempted before and after compiler/CMake fixes. It compiled 597 selected files; the first attempt failed on the `ExitProcess` attribute order, and the final run passed while producing both import libraries and the executable. Re-running that broad build after the final frontend-only navigation change was unnecessary because the generated C++ and CMake inputs were unchanged.
- One temporary log redirection failed immediately due to shell syntax. One backend build retry was needed after identifying a locked process. No agent, worktree, merge, or rebase conflicts occurred. No repository build command was run repeatedly without a reason: retries followed materialization compiler diagnostics and the missing `.lib` audit.
- For a similar task, validating one generated migration project earlier with `materialized_sources.json` would have exposed the `[[noreturn]]` and `.def` glob issues sooner and avoided one full generated-tree rebuild.

## Final Outcome

- Implemented DLL import declarations, one C-linkage block per library, `.def` rendering from the DB inventory, generated import libraries, and executable linking through the manifest-driven build.
- Removed the generated imported API helper machinery and generated `__imp_*` definitions; relocated imported library headers to `recode/libs`.
- Fixed imported declaration navigation paths for listing and Global Search and validated the extension through the migration profile.
- Remaining validation limitation: the source-materialization test target has one unrelated existing MASM assertion failure; the full frontend inventory test file has one unrelated existing expectation failure. Focused DLL path coverage, extension typecheck, C++ build, and manifest-driven recovered executable build pass.
