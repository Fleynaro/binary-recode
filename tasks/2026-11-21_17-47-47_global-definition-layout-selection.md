# Global Definition Layout Paths and Selection Synchronization

## Task Statement

Change materialized global definition paths so the definition source is stored beside its declaration header: `x.h` pairs with `x.cpp`, with no nested `definitions` directory. Add two-way selection synchronization for global definitions between generated `.cpp` files and the generated-file layout editor. Reuse the existing selection mechanism already used for global declarations and other generated entities, and add focused regression coverage. Validate the change in the `materialized-global-init-plan` paired worktree.

The user attached a screenshot showing the layout editor for `globals/definitions/default.cpp`, with 992 global definition members and the corresponding generated `.cpp` open beside it. The visible global rows have `definition` roles and CodeLens actions. A notification at the bottom says “Could not navigate to generated entity”, illustrating the broken source-to-layout selection path. The user clarified that the nested `definitions` folder should be removed and that selection must work from the editor to layout and from layout to editor.

## Execution Timeline

- 2026-11-21 17:47:47 UTC - Set the goal and created this report before investigation or implementation.
- 2026-11-21 17:48–17:58 UTC (approx.) - Traced generated-source identities, global source generation, source-tree publication, editor navigation, and the existing cursor-to-layout callback. Confirmed the selection callback is shared across generated entity kinds; global-definition map resolution was missing.
- 2026-11-21 17:58–18:02 UTC (approx.) - Changed global implementation paths to sibling `.cpp` paths, switched definition records to path-based generated-source IDs, and updated backend tests, mock paths, documentation, and SDK collection.
- 2026-11-21 18:02–18:04 UTC (approx.) - Added layout-to-editor and editor-to-layout regression tests. Fixed test-fixture mistakes found in the first extension-host runs (callback argument position, then Windows path casing); focused tests then passed.
- 2026-11-21 18:04–18:13 UTC (approx.) - Ran focused core and materialization checks, then built the RPC test target. The first RPC build found two incorrect `filesystem::path` arguments to a string-view helper; corrected both and reran successfully, with 7/7 CTest entries passing.
- 2026-11-21 18:13–18:18 UTC (approx.) - Ran `pnpm run dev:extension:migration` in the paired frontend worktree. Frontend production build, real backend build, packaging, and migration Extension Development Host launch all completed with exit code 0.
- 2026-11-21 18:18–18:20 UTC (approx.) - Ran the focused RPC case directly; the initial version passed. Added a backend cursor-resolution assertion to prove that a name range in the sibling `.cpp` resolves through `source/resolveSymbol` to the global entity.
- 2026-11-21 18:20–18:31 UTC (approx.) - The first rebuild attempt could not copy `abseil_dll.dll` while the profile backend was active. Stopped only the exact worktree `recode-backend.exe` process under the user's prior authorization. Rebuilt the RPC target; CTest passed 7/7 and the updated direct integration case passed. The active backend after this step belonged to the main checkout, so the profile was rerun at the end.
- 2026-11-21 18:31–18:35 UTC (approx.) - Reran `pnpm run dev:extension:migration` after all tests. Frontend and backend rebuilt, package preparation completed, and the extension host launched with exit code 0. Confirmed a live backend process at the worktree's `re\build\recode-backend.exe` path.

## Implementation Details

### Backend

- `core/domain/generated_source.cppm` pairs each declaration header with a sibling `.cpp` path and uses the general `generated-source:<relative path>` identity. The special global-definition identity was removed.
- Updated source materialization and RPC paths to resolve, seed, publish, and map definition members by their sibling `.cpp`. `source/file/get` and `source/map` derive the adjacent declaration layout when resolving a generated global-definition implementation.
- Updated `runtime/rpc/tests/integration/backend_service_source_file_tests.cppm` to check the sibling path, path-based file identity, source-map entry, shared-file membership, and cursor resolution to the global definition.
- Updated `runtime/rpc/API.md`, `services/source_materialization/README.md`, `sdk/patch/README.md`, `sdk/patch/recode_materialized_sources.cmake`, and `todo/materialized-global-initialization-plan.md` for sibling `.cpp` paths.

### Frontend

- `webview/src/components/GlobalVariableEditor.tsx` pairs `.h` and `.cpp` at the same directory level and keeps the layout editor available for either file.
- `extension/src/generatedSource.ts` resolves layout selection for a global definition through the selected `.cpp` source map without sending the header-only `globalId` filter. Cursor selection uses the existing generated-entity selection callback.
- Updated mock source paths and added focused tests for layout-to-editor navigation and editor-cursor-to-layout selection of a global definition.

## Problems and Resolutions

1. The first focused extension-host test passed its source-map case but the cursor-selection case had the callback in the wrong optional constructor slot. After fixing that fixture, a second run exposed path-case sensitivity in a Windows assertion. Normalized the fixture paths; both tests then passed.
2. The first RPC build rejected two calls passing `filesystem::path` to a `string_view` helper. Converted both arguments to generic strings and rebuilt successfully.
3. RPC builds printed a CMake module-location disagreement for `analyzer_pdb_universal` and `analyzer_demangler_microsoft`; Ninja continued, linked the backend and tests, and all CTest entries passed.
4. `cmake --build build --target recode_runtime_rpc_tests --parallel 4` failed in 0.4 seconds because this configured build does not expose that target name at the root. Switched to the repository's `build.bat rpc --test` wrapper.
5. The first post-profile `build.bat rpc --test ...` attempt failed in about 0.6 seconds because the active migration-profile backend held `abseil_dll.dll`. Verified the process executable path and stopped only that worktree backend process using the user's prior authorization. After testing, a backend from the main checkout was active, so reran the migration profile and confirmed the worktree backend was live.

## Validation

Passed focused checks:

- `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/globalVariableEditor.test.tsx tests/generatedSourceFileLayoutEditor.test.tsx` - 2 files, 11 tests passed (about 18.8 seconds).
- `pnpm --filter recode-vscode exec tsc -p test/tsconfig.json` - passed.
- `pnpm --filter recode-vscode exec vscode-test --config .vscode-test.mjs --grep "global definition"` - 2 focused extension-host tests passed (about 6.7 seconds), after the fixture fixes above.
- `$env:CMAKE_BUILD_PARALLEL_LEVEL = '4'; .\build.bat core --test --gtest_filter=CoreGeneratedSourceTest.GlobalDefinitionPathPairsDefaultAndCustomHeaders` - passed (about 23.2 seconds).
- `$env:CMAKE_BUILD_PARALLEL_LEVEL = '4'; .\build.bat source_materialization --test --gtest_filter=SourceMaterializationService.EmitsExternGlobalHeaderAndTypedDefinitionCompanion` - passed (about 60 seconds).
- `$env:CMAKE_BUILD_PARALLEL_LEVEL = '4'; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.GenericSourceFileSharesTypeFunctionAndGlobalMembers` - after two compile-fix retries, backend and RPC test binary built; CTest reported 7/7 passing in 48.80 seconds total test time. After adding direct cursor resolution, reran; CTest reported 7/7 passing in 50.02 seconds.
- `.\runtime\rpc\tests\recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.GenericSourceFileSharesTypeFunctionAndGlobalMembers` - updated focused case passed in 40.29 seconds and verified `source/resolveSymbol` returns the expected global ID from its `.cpp` name token.
- `pnpm run dev:extension:migration` - ran twice, each with exit code 0. The final run rebuilt frontend and backend, packaged the extension, launched the migration Extension Development Host, and left a live backend at `C:\RE\wt\materialized-global-init-plan\re\build\recode-backend.exe`.
- `git diff --check` - passed in both worktrees (backend emitted only a line-ending normalization warning for the edited plan document).

The pre-profile disk check showed approximately 42.3 GB free on `C:`. `pnpm run dev:extension:migration` completed successfully; the launched extension host and its backend process were present after the focused RPC tests.

## Performance and Process Reflection

Total wall-clock duration was approximately 47 minutes, 51 seconds (17:47:47–18:35:38 UTC). Estimated time: 9 minutes investigating source/layout flow, 5 minutes editing and fixing frontend tests, 17 minutes compiling backend/frontend targets, 3 minutes running tests, and 14 minutes waiting on builds, setup, and retries. Focused webview tests ran once (11 tests); extension-host tests were attempted three times (two fixture failures, then two passing); core and source-materialization focused tests each ran once; the RPC wrapper ran five times (two compile failures during initial integration, one successful build/test, one DLL-lock failure, and one successful rebuild/test); the direct filtered RPC integration case ran twice (43.19 and 40.29 seconds). The final CTest runs each reported 7/7 passing (48.80 and 50.02 seconds). The extra `cmake --build` target-name attempt cost 0.4 seconds. The DLL-lock retry cost 0.6 seconds before the authorized process stop. The long RPC rebuild was caused by CMake reconfiguring to the Visual Studio 2022 Community toolchain after the profile build had used a different compiler environment; this recompiled much of the module graph. Focused tests were used during iteration, with the required migration profile as final integration validation. No agents, parallel-worktree conflicts, or rebases occurred. Keeping the profile and test build on the same MSVC environment would avoid the repeated module rebuild.

## Final Outcome

The sibling path model, path-based identity, backend cursor resolution, and bidirectional global-definition selection coverage are implemented and validated. The migration profile built and launched successfully. Existing development materializations that use `globals/definitions/*.cpp` may need regeneration; no compatibility fallback was added for old development project data.
