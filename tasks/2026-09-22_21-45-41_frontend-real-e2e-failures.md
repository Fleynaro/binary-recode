# Execution Report: Frontend Real E2E Failures

## Task Statement

Fix the frontend so that all real end-to-end tests pass. In particular, the `test:e2e:real:damage` test currently fails because of the task recorded in `tasks/2026-09-22_17-06-44_derived-enter-expression.md`. Investigate the underlying cause, implement the necessary correction, and validate the complete frontend real E2E suite.

## Execution Timeline

- 2026-09-22 21:45:41 UTC: Located the paired frontend checkout with `scripts/show_project_paths.bat`; frontend path is `C:\RE\re-vscode`.
- 2026-09-22 21:46-21:48 UTC: Reproduced `pnpm test:e2e:real:damage`; the new derived-expression picker preserved `uint32_t` on focus, while the test appended another `uint32_t`, so no option matched.
- 2026-09-22 21:49-21:53 UTC: Added explicit picker input replacement and resilient option lookup/clicking. The first retry exposed a WebView blur/remount race; `TypePicker` now closes only when focus actually leaves the picker.
- 2026-09-22 21:53-21:55 UTC: Confirmed the damage scenario passed.
- 2026-09-22 21:57-22:01 UTC: The first complete-suite run found a separate type-parameter mutation defect: the extension incorrectly sent `targetKind: parameter` for a data-type signature parameter, causing the backend to parse `player` as an ordinal.
- 2026-09-22 22:03-22:09 UTC: Corrected type-parameter mutation routing and verified the isolated type-actions scenario.
- 2026-09-22 22:10-22:12 UTC: A subsequent complete-suite run exposed a flaky Global Search input step; strengthened the E2E synchronization with explicit focus and value verification.
- 2026-09-22 22:22-22:36 UTC: Completed real E2E suite successfully for all five isolated scenarios.
- 2026-09-22 22:37-22:42 UTC: Completed focused validation, reviewed the diff, and finalized this report.

## Implementation Details

The fix is in the paired frontend checkout:

- [`webview/src/components/TypePicker.tsx`](../../re-vscode/webview/src/components/TypePicker.tsx) now guards delayed blur handling against parent draft renders that replace the input while focus remains inside the picker. This preserves the dropdown during canonical expression editing.
- [`e2e/real-backend-smoke.test.ts`](../../re-vscode/e2e/real-backend-smoke.test.ts) explicitly replaces the default field type before selecting `uint32_t`, retries option lookup/clicking across React remounts, and verifies Global Search accepted its query before asserting results.
- [`extension/src/extension.ts`](../../re-vscode/extension/src/extension.ts) no longer labels data-type signature parameters as native function parameters. The backend receives no `targetKind` for `type-parameter`, allowing the type-owned parameter ID to be resolved by the type mutation path.
- The existing derived Enter behavior from [`tasks/2026-09-22_17-06-44_derived-enter-expression.md`](2026-09-22_17-06-44_derived-enter-expression.md) remains intact; no rollback or workaround was added.

## Problems and Resolutions

1. The derived-expression task changed picker focus behavior from an empty query to the canonical current expression. The damage test appended text without clearing the existing value. The test now models replacement explicitly.
2. Picker `onBlur` used a delayed unconditional close. Draft updates during input could invalidate the old element and close the new dropdown. The close callback now checks whether the current picker input still owns focus.
3. Type signature parameters were routed through the backend's native function-parameter branch, which requires numeric ordinals. The extension now routes them through the type-signature mutation branch.
4. Global Search input initialization was timing-sensitive after opening a restored WebView. Explicit click and value polling remove the race from the real E2E assertion.

## Validation

Focused and complete validation performed in `C:\RE\re-vscode`:

- `pnpm test:e2e:real:damage`: passed, 1 scenario passed and 4 unrelated scenarios skipped; final run completed at 2026-09-22 21:55 UTC in approximately 1m26s.
- `pnpm test:e2e:real:type-actions`: passed, 1 scenario passed and 4 unrelated scenarios skipped; final run completed at 2026-09-22 22:22 UTC in approximately 5m33s.
- `pnpm test:e2e:real`: passed all five isolated scenarios: listing, type-actions, type-editor, damage, and type-expression. Final suite ran from 22:22:07 to 22:36:36 UTC, approximately 14m29s.
- `pnpm --filter @recode/webview test -- tests/typePicker.test.tsx tests/dataTypeEditor.test.tsx`: passed 19 tests in 2.52s.
- `pnpm --filter @recode/webview test`: passed 19 files and 116 tests in 43.72s.
- `pnpm typecheck`: passed contracts, webview, and extension TypeScript checks.
- `pnpm --filter recode-vscode test`: passed extension source-mapping tests.
- `pnpm exec eslint extension/src/extension.ts webview/src/components/TypePicker.tsx e2e/real-backend-smoke.test.ts`: passed.
- `pnpm exec prettier --check extension/src/extension.ts webview/src/components/TypePicker.tsx e2e/real-backend-smoke.test.ts`: passed.
- `git diff --check`: passed.
- Real E2E artifacts are retained under `re-vscode/test-artifacts/e2e/`, including the final suite runs.

## Performance and Process Reflection

- Total wall-clock duration: approximately 56 minutes 22 seconds, from 21:45:41 to 22:42:03 UTC.
- Investigation and editing: approximately 14 minutes, including source inspection, three root-cause analyses, and four focused edits.
- Real E2E/build waiting: approximately 35 minutes across the initial damage run, two retries, isolated type-actions checks, and the final five-scenario suite. The expensive suite was run only after focused failures were corrected.
- Unit/static validation: approximately 2 minutes; focused tests ran once, full webview tests ran once, typecheck once, lint once, formatting once, and extension tests once.
- Real E2E command counts: damage was run three times (two diagnostic failures, final pass), type-actions was run twice (one post-fix pass and one final synchronization pass), and the complete suite was run three times (two diagnostic failures, final pass).
- Failed runs were environmental/behavioral diagnostics rather than hidden: the first damage run found stale input assumptions, the second found a WebView stale-element race, the third found the blur race; complete-suite runs then found type-parameter routing and Global Search synchronization issues.
- No worktree conflicts, rebases, blocked files, or duplicated implementation occurred. Generated E2E artifacts were ignored and no unrelated files were changed.
- A faster equivalent workflow would have run the complete suite once immediately after the initial damage fix, but the focused damage iterations were necessary to isolate the sequential React/Selenium races before spending another 14-minute full-suite run.

## Final Outcome

All requested frontend real E2E scenarios pass. The damage failure caused by the derived Enter-expression task is fixed without reverting canonical derived-expression preservation. Type-parameter native mutation and Global Search E2E synchronization were also corrected because they independently blocked the complete suite. Changes are uncommitted in `C:\RE\re-vscode`; no backend source changes were required.
