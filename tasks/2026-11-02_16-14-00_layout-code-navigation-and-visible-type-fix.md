# Generated Layout and Code Navigation Corrections

## Task Statement

Fix the generated file layout and code navigation behavior:

- Restore layout entries for any types that have an actual declaration/definition in the generated code. The previous zero-size filter removed some such types.
- Clicking a type in the generated-file layout must navigate to and select that entity in the code editor to the right; it must not open the type-editing form.
- Selecting an entity in generated code must select the corresponding layout member when a layout editor is open. This includes selecting the complete entity range, such as a structure or enum including its fields/elements.
- Inspect the attached screenshot. It shows the `engine.h` layout editor listing seven types while the code editor displays many additional generated typedefs and `namespace engine` type content; the arrow points to a generated type declaration not represented by a visible layout entry.

## Execution Timeline

- 2026-11-02 16:14:00 UTC: Started task and created this report before repository investigation.
- 2026-11-02 16:34 UTC: Resumed after context compaction; confirmed the affected code already had entity navigation and bidirectional selection wiring, then traced layout membership through the indexed file APIs and source-tree type renderer.
- 2026-11-02 16:35 UTC: Found that legacy type-file IDs did not resolve to an existing generic layout at the same physical path. A caller holding the older ID could therefore load or save a partial layout even though the C++ file also contained members from the generic layout.
- 2026-11-02 16:36 UTC: Canonicalized legacy-ID lookups and layout saves to the generic layout for the same path, kept legacy type members merged into the effective membership list, bounded the merge reserve without size overflow, and added a focused regression case.
- 2026-11-02 ~16:42 UTC: Traced missing visible rows to the UI filter on `hasSourceDeclaration`: pointer/array metadata could classify a type as comment-only even when its current materialized marker block contains a real declaration.
- 2026-11-02 ~16:50 UTC: Added a streamed, exact-header declaration check with a 16 MiB read cap and a one-header cache keyed by normalized path, size, and modification time. Added an RPC regression that keeps comment-only wrappers hidden but reveals an ID whose marker block contains a declaration.
- 2026-11-02 ~16:55 UTC: Removed the reverse-selection dependency on exact file IDs. The open layout now receives stable entity identity and highlights it only if it is a member of that layout, so an old `type-file.*` ID cannot suppress selection after canonicalization.
- 2026-11-02 17:00 UTC: Frontend typecheck and focused layout/source-mapping/protocol checks passed. The first run of the new RPC regression exposed a test-fixture setup error (permissions requested before creating the file); corrected the fixture.
- 2026-11-02 17:02 UTC: Rebuilt the focused RPC test executable and passed the three relevant integration cases.
- 2026-11-02 17:05-17:08 UTC: Ran `pnpm run dev:extension:real:ready`; frontend and real backend builds completed, and the ready-mode VS Code Extension Development Host launched successfully.
- 2026-11-02 17:13 UTC: Final review confirmed the report includes the visibility fix, both navigation directions, focused validation results, successful host launch, and the intentionally skipped full backend suite.

## Implementation Details

### Backend layout membership

- In [`runtime/rpc/service/backend_source_rpc.cppm`](../runtime/rpc/service/backend_source_rpc.cppm), resolving a legacy type-file ID now first checks whether a generic generated-source layout already owns the same exact path. If present, the generic layout is returned as the canonical physical-file identity; otherwise the legacy binding is synthesized as before.
- The layout mutation path applies the same canonicalization before validating the expected revision or manual member order. The effective file member list merges declarations from the legacy type binding at the exact path, so a generic layout cannot silently omit types that still contribute to that header.
- The type-member merge remains file-local and bounded to 50,000 members. Its capacity calculation now avoids overflowing when adding member counts.
- Added [`GeneratedLayoutMergesLegacyTypesIntoGenericFileMembership`](../runtime/rpc/tests/integration/backend_service_type_file_tests.cppm), which checks that a partial manual order is rejected when it omits a legacy type, a complete order is accepted, and lookups by both generic and legacy IDs return the canonical complete layout.

### Navigation and selection

- Inspected the existing frontend wiring in [`extension/src/generatedSource.ts`](../../re-vscode/extension/src/generatedSource.ts), [`extension/src/analysisPanels.ts`](../../re-vscode/extension/src/analysisPanels.ts), [`extension/src/sourceMapping.ts`](../../re-vscode/extension/src/sourceMapping.ts), and [`webview/src/components/GeneratedSourceFileLayoutEditor.tsx`](../../re-vscode/webview/src/components/GeneratedSourceFileLayoutEditor.tsx).
- Layout-row activation routes a stable file/member/role message to the extension host, which opens the managed C++ file in the editor column immediately to the right and selects the declaration. It does not route through the type/function/global edit forms.
- Native code selection resolves the source-map symbol back to a layout member; fields, enum values, and type parameters resolve to their owning type. Full aggregate selections have a bounded declaration-prefix fallback for cases where the selection endpoint is outside a mapped source token.
- The layout-row native navigation route remains the code editor route: it opens the materialized `.h`/`.cpp` in the editor column beside the layout and selects the entity's declaration token. The component regression now explicitly checks type-row navigation as well as functions.
- Code-to-layout selection now uses the stable `(entityKind, entityId)` pair instead of requiring the source-tree and layout panel file IDs to be identical. The WebView selects only a matching member in the currently open file, preventing stale IDs from suppressing a valid selection or highlighting an unrelated row.
- Type child mappings continue to resolve fields, enum values, and type parameters to their owning type. Complete struct/enum selections use the bounded declaration-prefix fallback already present in the source-mapping path.

### Materialized declaration visibility and performance

- In [`runtime/rpc/service/backend_source_rpc.cppm`](../runtime/rpc/service/backend_source_rpc.cppm), the default type-kind heuristic remains for descriptors with no source declaration, but a false candidate is promoted to visible when its exact `// <recode-type id="...">` block in the requested materialized header contains a non-comment, non-preprocessor C++ line. This preserves hidden comment-only pointer/array wrappers while exposing declarations that are actually in the editor.
- The check reads only the requested header, streams it line by line, and skips files larger than 16 MiB. It does not enumerate other type files, functions, symbols, or project entities. A one-entry in-memory summary stores at most 50,000 IDs and is invalidated by a path, size, or modification-time change; there is no additional disk storage. Repeated layout and row-navigation RPCs for the same unchanged file reuse the summary.
- Added [`GeneratedLayoutShowsTypesDeclaredInTheMaterializedHeader`](../runtime/rpc/tests/integration/backend_service_type_file_tests.cppm) to verify the comment-only baseline and declaration-backed visibility transition. The same focused run also covers zero-sized emitted function-signature aliases and legacy/generic file membership merging.

## Problems and Resolutions

- A legacy type-file ID and a generic generated-source file can refer to the same physical header while exposing different member sets. The legacy-ID path previously did not look up the generic file by path, so opening or saving through a stale binding ID could omit generic members. Resolution and mutation now canonicalize to the generic layout at that path and then merge the legacy declarations.
- Earlier broad searches emitted more output than useful because the backend file contains many unrelated source-generation paths. Follow-up inspection was narrowed to the exact RPC lookup/mutation functions, indexed query implementations, and renderer entry points.
- No full backend test suite will be run, following the user's explicit instruction. Validation will use the affected RPC integration test and targeted frontend checks.

## Validation

- Backend build, focused target: `cmd.exe /d /c 'call "C:\Program Files\Microsoft Visual Studio\18\Insiders\Common7\Tools\VsDevCmd.bat" -no_logo -arch=x64 -host_arch=x64 && cmake --build build/backend-tests --target recode_runtime_rpc_tests --config RelWithDebInfo'` — succeeded. The final build after the cache change took about 78 seconds; CMake printed pre-existing module-location disagreement diagnostics during dependency scanning but continued to a successful link. A non-fatal `C4834` warning also appeared in an unrelated source-map integration test.
- Backend focused integration tests: `.\build\backend-tests\runtime\rpc\tests\recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.GeneratedLayoutShowsTypesDeclaredInTheMaterializedHeader:BackendServiceIntegrationTest.GeneratedLayoutRetainsZeroSizedFunctionSignatureAliases:BackendServiceIntegrationTest.GeneratedLayoutMergesLegacyTypesIntoGenericFileMembership` — 3/3 passed, about 6.1 seconds command wall time (the test runner reported about 2.3 seconds). This focused command was run twice: the first run had 2/3 pass and the new case failed because the fixture tried to set permissions before creating the file; the elapsed time for that failed run was not captured in the retained command notes. After fixing the fixture and rebuilding, the second run passed 3/3.
- Frontend typecheck: `pnpm --filter @recode/webview typecheck` — passed, 6.6 seconds.
- Layout component test: `pnpm --filter @recode/webview exec vitest run tests/generatedSourceFileLayoutEditor.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` — 6/6 passed, 2.7 seconds command duration (1.54 seconds Vitest duration). Includes readable type labels, hidden comment-only wrappers, and layout-row code navigation.
- Extension typecheck: `pnpm --filter recode-vscode typecheck` — passed, 2.5 seconds.
- Source mapping: `pnpm --filter recode-vscode exec tsx tests/sourceMapping.test.ts` — passed, 1.5 seconds.
- Protocol routing: `pnpm --filter recode-vscode exec tsx --test tests/protocolBridge.test.ts` — 15/15 passed, 1.6 seconds.
- Integrated frontend launch: `pnpm run dev:extension:real:ready` — exit code 0 in about 155 seconds. Contracts, webview, extension, and real backend built; the ready-mode Extension Development Host started successfully. Vite emitted its existing large-chunk advisory.
- The full backend test suite was intentionally not run, following the user's explicit instruction.

## Performance and Process Reflection

From the report's 16:14 UTC start to the final report update around 17:14 UTC, total wall-clock time was approximately 60 minutes. Based on milestone timestamps, investigation and diagnosis took about 24 minutes and implementation plus fixture repair took about 14 minutes; these category estimates were not separately timed. Focused backend builds took approximately 169 seconds total (about 82 seconds for the first module rebuild, 9 seconds for the fixture correction, and 78 seconds after adding the one-file cache). Frontend checks took about 18 seconds, the successful RPC test command took about 6 seconds, and the integrated ready-mode build and launch took about 155 seconds. The remaining roughly 16 minutes covered incremental code review, command setup, progress updates, and waits that were not individually timed. The command runner returned session IDs for the two long CMake/launch operations, so a few bounded 30-second waits were needed to collect their final results; this was a tooling limitation rather than a code hang.

The first focused RPC run failed only in test setup and was fixed without changing production behavior. CMake module-scanning diagnostics and unrelated compiler warnings were non-fatal. No parallel agents/worktrees were used. The large integrated rebuild was run once at the end because the local frontend workflow requires a live compiled host; running it after each edit would have added several minutes without improving feedback. The bounded per-file scan and one-entry cache keep work proportional to one selected header, with no project-wide traversal and no disk-space cost.
## Final Outcome

Completed: materialized declarations no longer disappear solely because descriptor-kind metadata calls them wrappers; comment-only wrappers remain hidden. Layout-row clicks route to the adjacent native code editor, and code selections including aggregate children map back to the owning visible layout member without a strict file-ID match. Legacy/generic file identity handling remains covered. Focused backend and frontend checks passed, the ready-mode VS Code host launched successfully, and the full backend suite was skipped at the user's request.

Remaining limitation: headers larger than 16 MiB use the existing descriptor-kind visibility heuristic rather than a disk scan, so a stale or atypical declaration in such a header may still be filtered until a bounded/paged visibility API is designed. The scanner's one-entry cache is process-local and intentionally retains only the most recently scanned header's declaration IDs.
