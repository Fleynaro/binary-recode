# Execution Report: Imported Function Listing and Navigation

## Task Statement

Improve imported-library function presentation and navigation. Store generated library headers under `recode/types/libs/<library>.h`; remove the unsupported Go to Definition CodeLens action and definition-file layout control for imported functions; ensure an imported pointer row covers its full pointer width in the listing; and implement navigation between the imported declaration and its IAT listing entry. CodeLens Show Listing and clicking the declaration should navigate to the matching listing location. Clicking the IAT variable row should open the imported declaration, including when its file is not already open. Global Search should also open the declaration.

The user attached a screenshot showing a purple `WriteFile` import header above `__imp_WriteFile` at `0x14000C1A0`, with the following seven bytes still visible as separate rows. It also showed an imported declaration offering Edit Function, Show Listing, Go to References, and Go to Definition, plus a function layout editor with declaration and definition file controls. The requested behavior keeps declaration editing and removes the unsupported definition navigation/layout controls for imported functions.

Use only focused validation and the `dev:extension:migration` profile. Do not run the full backend test suite. Project instructions prohibit computer-use/UI automation, so validate live profile behavior through `rpc-agent.bat` and repository tests rather than operating the VS Code UI.

## Execution Timeline

- 2026-11-15 19:31:32 UTC — Began the task and created this report.
- 2026-11-15 — Confirmed the backend already emits imported function metadata and source-map prototype ranges. Found that the migrated `void_t *` pointer descriptor has size zero, explaining why the listing did not cover its eight-byte IAT slot.
- 2026-11-15 — Implemented per-library header paths, the x64 pointer-size fallback, imported declaration navigation, and import-only editor/layout behavior. Added focused regression assertions for pointer coverage, declaration layout, and IAT-row navigation.
- 2026-11-15 — Focused frontend tests passed (96 tests), and extension TypeScript checking passed. A direct backend build attempt outside the Visual Studio developer environment failed to find `stddef.h`; the normal migration-profile build then compiled the changed RPC backend successfully.
- 2026-11-15 — The first profile restart was blocked because the previous task-owned backend kept DLLs open. Stopped only that backend process, rebuilt successfully, then repeated the profile launch after a final navigation fallback change.
- 2026-11-15 20:15:07 UTC — Final migration profile reported success. Live RPC verified `WriteFile` at IAT address `0x14000C1A0`, its `types/libs/kernel32.h` declaration, an eight-byte IAT row, and seven covered continuation bytes.

## Implementation Details

- Updated imported-library header path generation to `types/libs/<library>.h` in [generated_source_repository.cppm](../runtime/rpc/service/source/generated_source_repository.cppm). Updated source-materialization and RPC expectations to use the new path.
- Added a pointer-width fallback in [backend_service.cppm](../runtime/rpc/backend_service.cppm): when a migrated pointer type has no stored size, use the target architecture width. The listing now assigns the IAT pointer an eight-byte extent on x64 and marks the next seven rows as covered.
- Preserved the import identity in listing metadata via `isImport`; expanded the migration integration assertions in [backend_service_project_tests.cppm](../runtime/rpc/tests/integration/backend_service_project_tests.cppm) to check the import header, IAT data row, eight-byte extent, covered continuation bytes, and declaration source map.
- Updated [generatedSource.ts](../../re-vscode/extension/src/generatedSource.ts) to suppress Go to Definition/Declaration on imported library headers, prefer the owning library header for imported function navigation, and open the mapped prototype. When the source inventory is stale or missing the header, it now resolves the declaration path from `function/get` and maps that declaration directly instead of falling back to a synthetic implementation file.
- Updated [FunctionPrototypeEditor.tsx](../../re-vscode/webview/src/components/FunctionPrototypeEditor.tsx) to hide the imported function's definition-file setting and its File layout action.
- Updated [CodeDataListing.tsx](../../re-vscode/webview/src/components/CodeDataListing.tsx) so clicking an IAT data row identified by its `__imp_` symbol name opens the adjacent imported function declaration. Added focused UI-component tests in [codeDataListing.test.tsx](../../re-vscode/webview/tests/codeDataListing.test.tsx) and [functionPrototypeEditor.test.tsx](../../re-vscode/webview/tests/functionPrototypeEditor.test.tsx).

## Problems and Resolutions

- **Migrated pointer extent was zero.** The live `listing/range` row had `dataTypeKind: pointer`, `dataTypeName: void_t *`, and `byteLength: 0`. The GZF-derived pointer descriptor omitted its size. The backend now derives the missing extent from target architecture; live RPC showed `byteLength: 8` and seven following rows with `coveredByDataType: true`.
- **Click detection initially relied on the displayed value.** After pointer decoding, the row displays the resolved pointer value while `symbolName` remains `__imp_WriteFile`. The row handler now checks `symbolName` as well as `value`, and a regression test clicks the named declaration button and checks the `openFunction` message.
- **Source inventory may not contain the import header yet.** Added a metadata/source-map fallback for imported function navigation so the generated `.cpp` fallback cannot win when the library declaration file is not in the cached tree.
- **First repeated profile build hit locked DLLs.** The backend launched by this task still held the build output. Verified its executable path and stopped only that process before rebuilding and relaunching.
- **Standalone CMake build invocation failed before compiling project code.** The RPC test target was not exposed by the active CMake configuration; a direct library-target invocation outside the Visual Studio developer environment then failed to locate MSVC's `stddef.h`. The supported `pnpm run dev:extension:migration` build entered the Visual Studio Developer Command Prompt and successfully compiled the changed backend modules.

## Validation

- `pnpm --filter @recode/webview exec vitest run tests/functionPrototypeEditor.test.tsx tests/codeDataListing.test.tsx --coverage=false` — passed 2 files and 96 tests in 91.15 seconds. This is focused component coverage for imported layout settings and IAT-row navigation.
- `pnpm --filter recode-vscode typecheck` — passed. It was run before the final profile build; the final profile independently rebuilt the frontend and TypeScript extension.
- `pnpm run dev:extension:migration` — final launch passed with exit code 0. It compiled the frontend, reused the successfully rebuilt RPC backend, packaged the extension, launched the migration backend, and started the Extension Development Host.
- Live `rpc-agent.bat` checks against the final migration profile — `project/status` reported `analysisStatus: ready`; `function/get` reported `WriteFile` at `0x14000C1A0` with declaration path `types/libs/kernel32.h`; `listing/range` reported an import header at that address, an IAT pointer row with `byteLength: 8`, and seven covered bytes. A prior `source/map` call returned prototype edit ranges for `WriteFile` at line 312 of the generated library header.
- `git diff --check` — passed in both backend and frontend checkouts. Git emitted a non-fatal line-ending notice for `source_text_rewriter_tests.cppm`.
- Full backend tests were intentionally not run, as requested. `ctest -N` only inspected the registered test inventory; it did not execute tests. The import integration assertion was updated but was not separately run as a backend test.
- VS Code UI interaction was not manually exercised because project instructions disable computer-use automation. Live RPC, source-map results, focused component tests, and a successful migration-profile launch provide the validation evidence available in this environment.

## Performance and Process Reflection

- Total wall-clock duration was approximately 43 minutes 35 seconds, from 19:31:32 UTC to 20:15:07 UTC. Most elapsed time was inspection and tracing source/listing behavior; the combined focused webview test took 91.15 seconds. The final frontend migration-profile build and launch took 26.23 seconds; an earlier profile build that compiled the backend took about 115 seconds. Other profile runs were incremental.
- Focused frontend tests ran once as an initial 17-test prototype-editor check and once as the final combined 96-test run. Extension typecheck ran twice; the final migration build also compiled the frontend and extension. No full backend test command was run.
- One short standalone CMake test-target build attempt failed because that target was not exposed in the active configuration. One direct library build attempt failed because MSVC headers were unavailable outside the developer shell. The official profile build supplied the required environment and passed. One profile retry failed on locked task-owned DLLs; stopping the task-owned backend resolved it.
- Two immediate RPC discoveries occurred before the new backend had published its manifest; retrying discovery succeeded. One intermediate RPC request used the previous migration project's image ID and correctly returned `Unknown image ID`; subsequent checks used the current profile's image ID.
- No parallel-agent or worktree conflicts occurred. A faster approach would be to inspect the migrated pointer type descriptor and query the live listing before changing frontend row behavior; that quickly revealed that the type was recognized but its extent was zero.

## Final Outcome

The requested per-library header path, import-only layout controls, pointer-byte collapsing, and two-way declaration/listing navigation are implemented. Global Search and listing-to-source navigation both resolve imported declarations through their prototype source map, including a fallback for stale or incomplete source inventories. The final migration profile is live and RPC-verified, and focused frontend tests pass.

The full backend suite was not run by explicit instruction. The focused migration backend integration assertion was updated but not executed; the changed backend compiled through the profile build and its pointer behavior was verified live over RPC. Manual VS Code interaction was not performed because computer-use is disabled by project instructions.
