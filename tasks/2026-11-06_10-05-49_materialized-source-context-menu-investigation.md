# Materialized Source Context Menu Investigation

## Task Statement

Investigate why the VS Code right-click context menu no longer offers commands to rename or change the data type of items in materialized source files, including structure fields, typedefs, and prototypes. Determine whether source mapping or another part of the command availability path regressed. The user reports that these actions worked previously and that F2 no longer works for either renaming or changing a type. Investigation only; do not change implementation files.

The user attached a screenshot of `composite_data_types.h` at `EngineConfig::world_i`, with the cursor on the `uint4` type token. The visible context menu contains standard C++ navigation commands and ReCode commands such as Open, Edit Generated File Layout, and Add Data Type, but no rename or change-data-type commands.

## Execution Timeline

- 2026-11-06 10:05:49 UTC — Began read-only investigation. The backend worktree already had numerous modified and untracked files; preserve them.
- 2026-11-06 10:07 UTC — Confirmed the frontend checkout is clean and traced context-menu and F2 enablement to generated-symbol resolution.
- 2026-11-06 10:10 UTC — Inspected backend type-header mapping and probed the only discovered live RPC backend. It was an unrelated migration-test fixture, not the GTA5 project.
- 2026-11-06 10:13 UTC — Located the only on-disk `composite_data_types.h` under `C:\RE\projects\gta5`; its current contents do not match the screenshot.
- 2026-11-06 10:16 UTC — Completed source-level investigation. No product code or project data was changed.

## Implementation Details

- No implementation files were changed. The frontend still registers Rename and Change Type in [extension/package.json](../../re-vscode/extension/package.json); their menu predicates depend on `recode.generatedRenameable` and `recode.generatedTypeChangeable`.
- F2 is explicitly bound to `recode.editAtCursor` in the same manifest and is gated by `recode.analysisSource`, `recode.generatedSymbol`, and `recode.backendReady`. `editAtCursor` dispatches by the exact source-map `editTarget` to type editing, rename, or other edit actions in [extension.ts](../../re-vscode/extension/src/extension.ts).
- [generatedSource.ts](../../re-vscode/extension/src/generatedSource.ts) fills those context keys after `source/resolveSymbol`. A null result clears symbol-related context keys; a lookup failure is written to the ReCode Output channel and also clears the keys. Thus a missing symbol mapping (or failure before the lookup) suppresses both context-menu entries and ReCode's F2 binding.
- Backend [resolution.cppm](../runtime/rpc/service/source/resolution.cppm) routes type-header cursor positions through `source/map`, selects the narrowest containing range, and returns null for an unmapped position. [source_map_builder.cppm](../services/source_materialization/src/source_map_builder.cppm) contains mappings for type declarations, field names, field type tokens, typedef targets, and function-signature tokens. The wire behavior is summarized in [API.md](../runtime/rpc/API.md).
- The screenshot cursor is on `uint4`, a type token: Rename is not expected at that position; Change Type is. Rename should be offered on the field identifier `world_i`. The absence of Change Type at the shown position still points to a missing/unavailable semantic mapping or inactive ReCode context.
- The only matching local file, [composite_data_types.h](../../projects/gta5/recode/types/ghidra/_root/composite_data_types.h), is currently 6,287 bytes and has no `EngineConfig`, `world_i`, or shown type ID. The `.recode/project.json` there identifies a GTA5 GZF migration. Therefore the editor buffer in the screenshot is stale relative to this on-disk file, or it belongs to a different project root. This matters because the backend source-map path reads current on-disk header bytes while the editor supplies its current line and character; stale buffer coordinates can miss all map ranges.
- The frontend checkout had no local changes. The backend worktree already contained unrelated modifications and was left untouched.

## Problems and Resolutions

- Initial worktree state was dirty across backend modules and reports. Kept these changes intact; only this task report was created.
- The first frontend `rg` searches used a nonexistent root-level `src/`; corrected to the actual `extension/src` and `webview/src` layout.
- A PowerShell wildcard passed to `rg` as `extension/src/*.ts` failed on Windows path parsing; reran searches against explicit directories.
- A broad `rg --files --hidden C:\RE\projects\gta5` command enumerated ignored `.recode` object and event files, producing excessive output and taking about 9.7 seconds. It was not repeated; subsequent checks targeted the specific header and metadata file. It was read-only and wrote no disk data.
- A broad multi-file backend diff produced truncated, noisy output. Relevant source-map functions were then inspected directly.
- `rpc-agent.bat discover` found one live backend, but `project/status` showed it served a temporary `test_analyzers_integration.exe` fixture rather than `C:\RE\projects\gta5`. No source-map RPC was sent to that unrelated project. The user's active backend and its diagnostics were not available in the discovered RPC set, so the precise runtime cause cannot be confirmed from this session.

## Validation

- Read-only inspection only; no builds or tests were run, consistent with the investigation-only request.
- Confirmed frontend registration and predicates by inspecting `extension/package.json` and command dispatch in `extension/src/extension.ts`.
- Confirmed the context-key update path and error logging in `extension/src/generatedSource.ts`.
- Inspected backend `source/resolveSymbol`, type-file `source/map` construction, `map_type_file`, and the API contract; no source-mapping code was changed.
- Ran `runtime/rpc/rpc-agent.bat discover` and one read-only `project/status` call. The only live instance was unrelated to the screenshot project; operation ID `op_f98d72ef47434336ac6f5e3b8f49f418`, trace ID `dca96f92218f0efd0aa5bbeef1cc10d8`.
- Inspected the current local header and project descriptor. The header did not contain the screenshot's symbol or type ID.
- No generated artifacts, test output, or other project files were written.

## Performance and Process Reflection

- Total wall-clock duration: about 11 minutes (10:05:49–10:16 UTC).
- Estimated time: about 9 minutes investigating, under 1 minute creating/updating this report, and about 10 seconds lost to incorrect search roots and overly broad output. No build/test or external wait time.
- No tests/builds were run; source and command registration were sufficient to identify the shared gate, while a valid live backend for the target project was unavailable.
- One read-only RPC status call completed in under 1 second. No validation command was repeated for runtime or build reasons.
- No parallel agents or worktrees were used. Existing worktree modifications were preserved.
- Process improvement: constrain filesystem searches to the target generated header and its project descriptor before inspecting project metadata; avoid listing the full ignored `.recode` object store.

## Final Outcome

- The command registrations are present. The strongest code-level explanation is that the cursor symbol is not resolving through `source/resolveSymbol`, or the current editor buffer's coordinates do not correspond to the on-disk header being mapped. That shared gate explains why both the custom context-menu entries and F2 can disappear together.
- The local header no longer matches the screenshot, so this investigation could not reproduce the exact source-map request or determine whether the cause is stale editor content, project mismatch, map construction, or a runtime RPC failure.
- No product/source changes were made; this report is the only task-created file.
- Follow-up evidence needed for a definitive root cause: the active document's full path and current file contents, plus its ReCode Output messages or a `source/resolveSymbol` request against that same open project and cursor coordinate.
