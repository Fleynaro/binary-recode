# Shared Entity Editor Header and Optional Function Declarations

## Task Statement

Unify the top-level editor header used by data types, functions, and global variables. The common header must show the entity kind and identity, its generated file binding, and up/down navigation among all entities assigned to the current file. Keep entity-specific editing controls in each editor while reusing the shared header and binding experience.

Rename the function editor from "Function Prototype Editor" to "Function Editor" and move its generated-file controls into the Header binding dialog. Functions may use linked or independent declaration (`.h`) and definition (`.cpp`) paths. A declaration is optional: the user must be able to choose definition-only mode, and the backend must preserve that choice when the function is refreshed or rematerialized. Types and globals have one file binding. Move the global binding controls into the shared header and remove the old body-level binding section.

Use the existing indexed exact-file lookup to navigate members without loading the project inventory or issuing one detail request per member. Keep generated editor views read-only, and keep editable source operations separate.

The user attached three screenshots. Screenshot 1 shows the Data Type Editor header with a STRUCT label, an up/down entity selector, and a bound header path; this is the visual model for the common header. Screenshot 2 shows the old Function Prototype Editor title and body-level Generated File Locations panel with linked `.h`/`.cpp` controls; the title and binding placement must change. Screenshot 3 shows the Global Variable Editor's body-level declaration-file field and File layout button; those controls must move into Header binding, with the common file-member navigator.

The user explicitly asked not to run the full backend test suite. Run focused validation only.

## Execution Timeline

- 2026-11-02 13:07:58 UTC: Started work and created this report before repository investigation.
- 13:08-13:12 UTC: Located the frontend checkout and inspected the type, function, and global editor flows. Confirmed that `source/file/get` provides ordered mixed-kind members for one exact file, allowing navigation without a new project-wide RPC.
- Implementation: Added the shared header and migrated type, function, and global file-binding controls. Added linked/unlinked function paths and an explicit optional declaration control. Updated frontend tests and backend handling for an empty declaration path.
- Validation: Ran focused frontend checks and the RPC test target build. The exact optional-declaration integration test initially exposed missing durable builder input in its setup; updated the test to materialize the function first and reran it successfully.
- Focused relocation validation: Attempted `FunctionLocationMoveRefreshesAtAssignedFiles` twice. Both attempts timed out before reaching the relocation assertions because the selected function never became materialized in the test source inventory. A brief diagnostic rerun confirmed the completed queue record still had `materialized: false`. A setup change did not resolve this, so it was removed.
- 2026-11-02 13:59 UTC: Completed the focused RPC target rebuild, checked the relevant diffs for whitespace errors, and finalized this report.

## Implementation Details

- Added the reusable [EntityEditorHeader](../../re-vscode/webview/src/components/EntityEditorHeader.tsx) with entity identity, generated-file path, Header binding dialog, and same-file navigation. It requests the exact current file and navigates the returned members by `{ entityKind, entityId }`.
- Updated [DataTypeEditor](../../re-vscode/webview/src/components/DataTypeEditor.tsx), [FunctionPrototypeEditor](../../re-vscode/webview/src/components/FunctionPrototypeEditor.tsx), [GlobalVariableEditor](../../re-vscode/webview/src/components/GlobalVariableEditor.tsx), and [App](../../re-vscode/webview/src/components/App.tsx) to use the common header. Function UI is titled "Function Editor"; its Header binding dialog supports linked paths, independent declaration/definition paths, and definition-only mode. Global and type bindings use the single-file form. The global editor's prior body-level binding controls were removed.
- Extended [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm) so an empty declaration path removes the function's declaration membership while retaining its definition owner. Empty definition paths remain invalid. Definition-only generation omits the function's declaration header and self-include, and refresh publication writes only the assigned definition file.
- Updated [function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm) and [backend_service.cppm](../runtime/rpc/backend_service.cppm) so generated-source dependency includes and returned function metadata respect the missing declaration binding.
- Documented the empty declaration-path contract in [API.md](../runtime/rpc/API.md). Added focused integration coverage in [backend_service_source_mutation_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm), including invalid empty definition paths, declaration removal, retained definition path, no declaration self-include, and preservation across a targeted refresh.
- Updated frontend editor tests in [entityEditorHeader.test.tsx](../../re-vscode/webview/tests/entityEditorHeader.test.tsx), [dataTypeEditor.test.tsx](../../re-vscode/webview/tests/dataTypeEditor.test.tsx), [functionPrototypeEditor.test.tsx](../../re-vscode/webview/tests/functionPrototypeEditor.test.tsx), and [globalVariableEditor.test.tsx](../../re-vscode/webview/tests/globalVariableEditor.test.tsx).

## Problems and Resolutions

- The first focused `FunctionDeclarationCanBeDisabled` run failed because the fixture had not produced a durable function builder input before the synchronous location mutation. The test now calls the existing `decompiler_get_when_ready` helper before removing the declaration; it then passes and checks the generated `.cpp` contents.
- `FunctionLocationMoveRefreshesAtAssignedFiles` timed out before its move assertions. The task queue showed the function task as completed, while source-tree status remained idle with `completedFunctions: 0` and the function file marked `materialized: false`. The attempt to prepare the artifact first did not resolve the inventory wait, so that unnecessary test setup edit was removed. This limits validation of the broader move/rematerialization path; the optional-declaration test itself passes.
- The repository's `build.bat rpc --test` path could not publish its binary because active backend processes held shared output DLLs open. Those processes were left untouched. The test target was built directly under `build/backend-tests` instead.
- Direct CMake initially failed when run without the Visual Studio developer environment, and the root `build` tree has no `recode_runtime_rpc_tests` target. Using `VsDevCmd.bat` and the existing `build/backend-tests` tree resolved both setup issues. CMake emitted existing module-location disagreement diagnostics for two analyzer modules, but Ninja completed the target build successfully.

## Validation

- `pnpm --filter @recode/webview typecheck` - passed, 11.91 seconds, one run.
- Focused Vitest command: `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/dataTypeEditor.test.tsx tests/functionPrototypeEditor.test.tsx tests/globalVariableEditor.test.tsx tests/entityEditorHeader.test.tsx` - final run passed 4 files and 41 tests in 13.50 seconds. An earlier run failed on stale editor expectations; the expectations were updated before the final run.
- `pnpm --filter @recode/webview build` - passed, 8.39 seconds, one final run. The bundler noted a large JavaScript chunk; this did not fail the build.
- `git diff --check` on the affected backend and frontend files - passed.
- `cmake --build build/backend-tests --target recode_runtime_rpc_tests --parallel 8` under `VsDevCmd.bat` - production RPC and focused test target built successfully. The initial clean target build took about 116.7 seconds; subsequent focused target rebuilds took 16.5, 16.8, and 10.5 seconds. No full backend suite was run.
- `BackendServiceIntegrationTest.FunctionDeclarationCanBeDisabled` - initial run failed in 1.99 seconds due to missing fixture builder input. After fixing setup, two focused runs passed in 2.76 and 2.82 seconds.
- `BackendServiceIntegrationTest.FunctionLocationMoveRefreshesAtAssignedFiles` - failed twice before reaching the relocation assertions, after 184.4 and 183.6 seconds. A short diagnostic run also confirmed `materialized: false`. The failure is recorded rather than hidden; it is a test-fixture/source-publication limitation still requiring investigation.
- `pnpm run dev:extension:real:ready` built the frontend but failed at backend publication because the active backend processes locked shared binaries. The extension was prepared with `node tools/package-extension.mjs --prepare-only --real-backend`, then the integrated VS Code Extension Development Host was successfully launched with `BINARY_RECODE_BACKEND_PATH` pointing to the isolated `build/backend-tests` backend. The launched window was left open.

## Performance and Process Reflection

- Total wall-clock duration: approximately 51 minutes 13 seconds (13:07:58-13:59:11 UTC).
- Frontend typecheck, focused tests, and bundle build took about 34 seconds combined. The initial backend target build took about 117 seconds; three incremental target rebuilds took about 44 seconds combined.
- Two long focused source-publication waits consumed about 6 minutes 8 seconds total, plus one short diagnostic. Both timed out before the tested move logic. This was the largest avoidable wait; checking source-task publication status earlier or using a test that asserts the synchronous mutation result directly would make future iterations faster.
- Most remaining time went to tracing shared editor state, generated-file RPC behavior, decompilation-index artifact reuse, and fixing test setup. There were no parallel-agent or worktree conflicts.
- The user explicitly requested no full backend suite, so validation stayed focused. In a future iteration, first verify that the fixture's durable publisher marks the selected function materialized, then run the relocation test once with a bounded timeout; avoid repeating its 180-second wait when the queue state is already terminal.

## Final Outcome

The editors now share one header and same-file entity navigation. Function binding supports linked paths, independent declaration and definition paths, and a definition-only option. Backend RPC and refresh metadata preserve an absent declaration while keeping the definition assigned; focused optional-declaration coverage passes.

The complete backend suite was intentionally not run per the user's direction. The focused relocation test still fails before its assertions because source publication does not make the selected fixture function visible as materialized, so that separate move/rematerialization path is not fully validated by this task. The frontend and backend target build checks pass, and the integrated frontend session is running with the isolated backend.
