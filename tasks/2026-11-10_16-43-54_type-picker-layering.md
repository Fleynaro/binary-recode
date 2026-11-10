# Task Execution Report: Type Picker Layering Investigation

## Task Statement

Investigate the frontend issue where the data type picker appears underneath other controls. Identify the implementation and layout boundaries responsible, and recommend where to fix the layering so the picker remains above controls throughout the frontend. This turn is investigation only: do not change implementation files.

The user attached a screenshot of the Function Editor for `engine::Ped::Ped`. It shows the parameter type menu opened for `param_1`; the dropdown is painted underneath neighboring parameter controls, and a red arrow points to the obscured menu. The user explicitly asked to leave code untouched and only find where the fix belongs.

## Execution Timeline

- 2026-11-10 16:43:54 UTC — Began investigation and created this report before inspecting implementation. Located the frontend checkout with `scripts/show_project_paths.bat`.
- 2026-11-10 — Located the shared `TypePicker`, traced the screenshot path through `FunctionPrototypeEditor` and `SignatureEditor`, and inspected the existing anchored portal and current stacking regression coverage.
- 2026-11-10 16:48:40 UTC — Completed the read-only investigation and finalized findings. Total elapsed time was approximately 4 minutes 46 seconds, based on the start and final clock readings.

## Implementation Details

- The shared picker renders its listbox as an absolutely positioned `z-50` child of the input wrapper in [TypePicker.tsx](../../re-vscode/webview/src/components/TypePicker.tsx#L343). This keeps it inside whichever table row and scrolling container hosts the picker.
- The screenshot path is `FunctionPrototypeEditor` → `SignatureEditor`: [FunctionPrototypeEditor.tsx](../../re-vscode/webview/src/components/FunctionPrototypeEditor.tsx#L653). The parameter table in [DataTypeEditor.tsx](../../re-vscode/webview/src/components/DataTypeEditor.tsx#L1221) has `overflow-auto`; its rows are absolutely positioned and each uses `transform: translateY(...)` at line 1245. The picker is rendered inside each row at line 1260. A row transform creates a stacking context, so the menu's local `z-50` cannot paint above later sibling rows. The scrolling table can also clip the menu at its bounds.
- The likely central fix point is `TypePicker.tsx`, so the behavior is corrected consistently for all its owners: function parameters and return types, data type fields/signatures, typedef targets, and global variables. Raising only the function parameter row would address sibling painting but would leave scroll clipping and other picker owners unresolved.
- The frontend already has an anchored portal implementation in [EntityEditorHeader.tsx](../../re-vscode/webview/src/components/EntityEditorHeader.tsx#L195). It renders outside the scrolling surface into the nearest dialog or `document.body`, positions the menu with `position: fixed`, recalculates on resize and captured scroll events, and can flip the menu above the anchor when space below is limited. The implementation could be reused or generalized for `TypePicker`, with its portal hosted in a shared overlay layer above editor controls.
- A local workaround exists only for the virtualized structure field table: [TypeEditorTables.tsx](../../re-vscode/webview/src/components/TypeEditorTables.tsx#L323) raises the active row to z-index 1000. Its callback is connected at line 501. This workaround is not present in the function signature parameter table and still does not escape the table's overflow clipping.
- Existing coverage confirms the gap: [typeEditorTables.test.tsx](../../re-vscode/webview/tests/typeEditorTables.test.tsx#L298) asserts the structure row's elevated z-index, and [data-type-editor.test.ts](../../re-vscode/e2e/data-type-editor.test.ts#L808) uses `document.elementFromPoint` to confirm a structure field option is topmost. [functionPrototypeEditor.test.tsx](../../re-vscode/webview/tests/functionPrototypeEditor.test.tsx#L347) checks option selection but does not check hit testing or visual stacking in the parameter table. A focused regression should exercise that parameter picker and verify an option remains the topmost hit target where rows overlap.

No frontend implementation file was changed. The only created/updated file is this required task report.

## Problems and Resolutions

- An initial search assumed the frontend had a root-level `src` directory. `rg` returned “The system cannot find the file specified”; inspection showed the source is under `webview/src`, and subsequent searches used the correct paths. The failed search took approximately 0.3 seconds.
- One combined `rg` command had PowerShell quoting that produced an invalid regular expression. A separate source inspection located the dialog and portal behavior. The failed attempt took approximately 0.4 seconds.
- One combined PowerShell `Get-Content`/conditional command had a parser error. The files were then read with smaller `Get-Content -LiteralPath` commands. The failed attempt took approximately 0.5 seconds.
- Frontend `git status --short` emitted `warning: unable to find all commit-graph files` but returned no changed-file entries. This did not prevent source inspection.

## Validation

- `& 'scripts/show_project_paths.bat'` in `C:\RE\re` — succeeded; reported frontend checkout `C:\RE\re-vscode`.
- `rg --files -g AGENTS.md -g '!node_modules' -g '!out' -g '!dist'` in the frontend — succeeded; found the frontend root `AGENTS.md`.
- `rg -n "TypePicker|TypeExpression|typePicker|type-picker|typeahead|combobox|listbox" webview/src webview/tests` — succeeded; located the component, owners, and related tests.
- `rg -n "z-index|zIndex|overflow:|overflow-|position: (relative|absolute|fixed|sticky)|position=" webview/src` — succeeded; located clipping, stacking, and portal patterns.
- Read relevant source and tests with `Get-Content -LiteralPath`; inspected `git status --short` in both checkouts.
- No tests or builds were run because implementation was explicitly out of scope and the user asked for investigation only.

## Performance and Process Reflection

- Total wall-clock duration: approximately 4 minutes 46 seconds (16:43:54–16:48:40 UTC).
- Investigation and source review used approximately 4 minutes 44 seconds; report creation and final update used under 2 seconds combined. These are estimates based on the task clock and tool-call timings.
- Builds, tests, and waiting: 0 seconds. No code edits, agents, or worktree operations were used.
- Three command attempts needed correction (wrong initial search root and two PowerShell quoting/parsing issues), costing approximately 1.2 seconds of tool time in total. The source-layout error was resolved by listing the frontend directories first; the other searches were split into simpler commands.
- The investigation stayed focused on the screenshot's shared picker path and compared it with the existing anchored portal and relevant regression tests. For a follow-up implementation, the quickest validation path is a focused component test plus a browser hit-test for the function parameter table, followed by the required focused frontend checks.

## Final Outcome

- Root cause identified: the shared type picker menu is absolutely positioned inside transformed parameter rows and an overflow-scrolling table. Its z-index is local to the row stacking context, and its parent scroll viewport can clip it.
- Recommended fix location: centralize the change in `TypePicker.tsx` and render its menu through an anchored portal in a shared overlay layer, reusing or generalizing `AnchoredPopover` positioning behavior. Preserve the existing keyboard, blur, option selection, and dialog behavior; validate the parameter-table hit target in a focused regression.
- No implementation changes were made, as requested. The suggested fix and regression coverage remain follow-up work if implementation is authorized.
