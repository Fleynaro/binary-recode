# Native Type Picker Right-Click Completion

## Task Statement

The user initially requested that right-clicking the keyboard-highlighted native type-picker row copy its type into the input without closing the dropdown, and that the footer briefly describe Right Arrow and right-click alongside `*` and `[x]` suffix syntax. Investigation showed the supported native QuickPick API does not expose row context-menu events. The user then selected the native QuickPick alternative: add a per-row action button, which uses left-click rather than right-click, and keep the picker open. The footer must describe the actual supported actions accurately.

## Execution Timeline

- 2026-09-23 17:01:47 UTC: Began task in the existing paired worktree from the preceding type-picker change.
- 2026-09-23 17:02 UTC: Confirmed the frontend worktree is clean and captured the current native QuickPick implementation; investigating native right-click event support.
- 2026-09-23 17:04 UTC: Inspected VS Code 1.137.0 QuickPick and list sources. The native list handles contextmenu internally by selecting the row; QuickPick turns that selection into acceptance. Its extension API exposes item arrays/acceptance events but not the originating mouse button.
- User selected preserving native QuickPick with a per-row action button (left-click) instead of replacing the picker to obtain literal right-click support.
- Implemented the row button, updated the footer help text, and extended the mock E2E scenario to complete a type through the action button and append an array suffix.
- The first two E2E attempts exposed locator assumptions: the row has no `data-quick-input-id`, and the action tooltip is exposed as `aria-label`, not `title`. Inspected the live DOM and corrected the selector.
- 2026-09-23 17:31 UTC: Focused native VS Code E2E passed for both Right Arrow and row-button completion; focused compile, lint, unit, and formatting checks passed.
- 2026-09-23 17:36 UTC (approx.): Reviewed the final diff, appended module-local review records, and reran the targeted final static/test checks.

## Implementation Details

- Backend worktree: `../../wt/player-type-completion/re` on branch `re/player-type-completion`.
- Frontend worktree: `../../wt/player-type-completion/re-vscode` on branch `re-vscode/player-type-completion`.
- The preceding task's implementation is already present in this paired worktree; this task will extend it without creating another worktree.
- The picker is `vscode.window.createQuickPick` in [`extension/src/extension.ts`](../../re-vscode/extension/src/extension.ts); the help text is in `picker.items` on the always-visible “Use typed expression” row.
- VS Code 1.137.0 internal source (`src/vs/platform/quickinput/browser/quickInputList.ts`) handles a row contextmenu by calling `setSelection`; `src/vs/platform/quickinput/browser/quickInput.ts` emits selection and acceptance without forwarding the mouse button to extensions. Consequently the existing `onDidAccept` handler closes the picker for right-click just as it does for other accepts.
- The extension API offers `QuickPickItem.buttons` and `onDidTriggerItemButton`, but this is an explicit item action rather than a right-click event. A true, non-closing right-click cannot be implemented through the supported native QuickPick API. A custom picker surface can listen for `contextmenu`, but would replace the native overlay and its built-in styling/integration.
- Added a per-type trailing arrow action (`QuickPickItem.buttons`) handled by `onDidTriggerItemButton`; it copies the clicked row's canonical type label through the shared completion helper and leaves QuickPick open.
- Updated the footer to say “Right Arrow or row button fills type; append * or [N], then press Enter.” This accurately documents the selected alternative and does not claim right-click support.
- Extended [`e2e/native-type-picker.test.ts`](../../re-vscode/e2e/native-type-picker.test.ts): the pointer expression uses Right Arrow; the array expression uses the row button; both assert the source version is unchanged until Enter.
- The user's selected alternative intentionally does not implement literal right-click. The action button requires a primary/left click.

## Problems and Resolutions

- Native API limitation: no extension-visible right-click event or mouse-button metadata exists for QuickPick selection/acceptance. Resolved the UX decision by using the row button selected by the user; true right-click remains intentionally unsupported.
- E2E row-button locator initially failed because `QuickPickItem.id` was not rendered as the assumed `data-quick-input-id`; a second selector failed because VS Code exposes the button tooltip as `aria-label`, not `title`. Live DOM inspection showed the action has `aria-label="Insert this type into the input"`; the E2E now locates that accessible attribute and passes.
- An E2E test compile failed once because a diagnostic callback referenced `document` in a Node TypeScript context; changed it to a Selenium `executeScript` string and removed the temporary diagnostic. Another E2E compile caught the driver's `false | undefined` wait result; added an explicit guard.

## Validation

- `pnpm --filter recode-vscode typecheck`: passed twice (13.44 s and 1.73 s).
- `pnpm --filter recode-vscode test`: passed twice (6.87 s and 0.60 s).
- `pnpm exec tsc -p e2e/tsconfig.json`: six invocations total; four passed (8.93 s, 1.24 s, 1.53 s, 1.65 s), and two temporary diagnostic iterations failed (14.51 s due to the driver's wait union type; 1.30 s due to `document` not existing in the Node TS library). Both failures were corrected.
- Targeted ESLint passed twice (19.82 s, 3.50 s).
- Targeted Prettier checks passed five times (0.89 s, 7.20 s, 0.42 s, 0.63 s, 0.81 s).
- `pnpm test:e2e --test-file native-type-picker.test.js`: three runs total; the first two failed on incorrect test selectors (47.99 s, 57.10 s); the final run passed one native VS Code test covering both completion methods and the array suffix (38.83 s).
- The E2E runner's build, package, and mock-backend setup succeeded on every run. Final `git diff --check` and frontend worktree status review passed; only the intended extension, E2E, and module review-report files are modified.

## Performance and Process Reflection

- Total wall-clock duration: 35 min 48 s, from 2026-09-23 17:01:47 UTC to 17:37:35 UTC. This includes the pause while the user selected the native row-button alternative.
- Investigation of native QuickPick behavior took approximately 3 min. Measured frontend command execution took approximately 3 min 49 s, including 2 min 24 s across the three focused E2E invocations. Editing, interactive decision wait, and report writing account for the remaining elapsed time; exact division was not instrumented.
- No worktree conflicts or duplicated implementation work observed.
- The first two E2E attempts were focused locator-debug retries; both produced artifacts/screenshots that identified the needed accessible locator. No full E2E suite was run because the single focused native test covers both methods.
- Process improvement: check QuickPick accessibility attributes during initial DOM inspection before choosing a Selenium row selector.

## Final Outcome

- Complete according to the user's selected native alternative: each type has a non-closing row action button; Right Arrow remains available; the footer describes both methods and the suffix syntax. Literal right-click remains unsupported by the native QuickPick API and is explicitly not claimed. Focused validation and module-local review records are complete.
