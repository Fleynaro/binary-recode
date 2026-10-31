# Execution Report: Navigate from Generated Global Declarations to Listing

## Task Statement

Implement reverse navigation from a generated global-variable declaration to its data row in the Code/Data Listing. When the user clicks a global variable in a generated `.h` file, open or reveal the Listing and navigate to the corresponding variable address. Preserve the existing forward navigation from the Listing to the declaration.

The user attached a screenshot showing the Listing row `bool c_exit_complete = false` at address `0x140017AF8` on the left and the corresponding generated declaration `extern bool c_exit_complete;` in `globals/default.h` on the right. The declaration is inside marker `Symbols:5060`; an arrow points from the source declaration toward the Listing row.

## Execution Timeline

- **2026-10-31 18:31:57 UTC** - Started investigation and created this report before source changes.
- **2026-10-31 18:33 UTC** - Located the VS Code checkout with `scripts/show_project_paths.bat` and traced generated-header symbol resolution, global search addresses, and migration-owned Listing navigation.
- **2026-10-31 18:35 UTC** - Chose a bounded reuse of indexed `search/global` pages because source-symbol resolution returns the stable global ID but not its address. Added exact-ID matching and a latest-click guard.
- **2026-10-31 18:36-18:38 UTC** - Implemented the mouse-click route, focused tests, telemetry correlation, and error logging. Corrected one stale-navigation outcome type error and formatted the touched files.
- **2026-10-31 18:39 UTC** - `pnpm run dev:extension:real:migration` built the frontend and real backend, packaged the extension, and started the migration-mode Extension Development Host in 28.7 seconds.
- **2026-10-31 18:39-18:40 UTC** - Removed unrelated Prettier churn from the two existing large source files, reapplied only the intended edits, and reran focused tests and static checks successfully.

## Implementation Details

Added bounded generated-global click detection and stable-ID target lookup in [globalListingNavigation.ts](../../re-vscode/extension/src/globalListingNavigation.ts). The extension now reacts only to mouse clicks on identifier characters within `globals/default.h`, verifies the clicked token with the backend resolver (`entityType: global`, `editTarget: name`), then finds its address through up to three indexed 30-result global-search pages.

The source-resolution RPC receives the navigation operation ID in [generatedSource.ts](../../re-vscode/extension/src/generatedSource.ts). [globalSearchView.ts](../../re-vscode/extension/src/globalSearchView.ts) routes that address to the migration-owned Listing when available and falls back to the standalone Listing. The handler in [extension.ts](../../re-vscode/extension/src/extension.ts) records a correlated operation, ignores stale clicks, and logs failures to the extension output without adding success toasts. Focused behavior tests are in [globalListingNavigation.test.ts](../../re-vscode/extension/tests/globalListingNavigation.test.ts), registered in the extension test script.

## Problems and Resolutions

Source resolution did not include the global variable's address. Rather than add a new backend RPC and transport contract, the implementation reuses the existing indexed `search/global` request and matches the stable ID. The lookup is explicitly capped at three pages of 30 rows each; if an unusually common name places the symbol beyond that window, navigation logs a failure instead of choosing another same-named global.

The first validation pass after adding latest-click cancellation exposed a TypeScript union that omitted the `cancelled` outcome. The outcome type was widened to match `ExtensionTelemetry.endOperation`; type checking then passed. An initial Prettier check found formatting differences in the large existing files. Running `prettier --write` on those whole files created unrelated churn, so those files were restored and the narrow edits reapplied. The final formatter check covered the new helper, its tests, and the package script; ESLint and TypeScript checks covered all changed source files.

## Validation

Validation and launch results:

- `pnpm exec tsx --test tests/globalListingNavigation.test.ts` in `C:\RE\re-vscode\extension`: **3 passed, 0 failed**, about 0.23 seconds of test duration on the final run. The focused test command was run four times while iterating; every run passed.
- `pnpm run typecheck` in `C:\RE\re-vscode\extension`: **passed** in 3.73 seconds on the final run. It was run four times; one intermediate run caught and then verified the fix for the cancelled-outcome type.
- `pnpm exec eslint extension/src/extension.ts extension/src/generatedSource.ts extension/src/globalSearchView.ts extension/src/globalListingNavigation.ts extension/tests/globalListingNavigation.test.ts` in `C:\RE\re-vscode`: **passed** in 6.52 seconds on the final run. It was run three times; the first invocation took about 32 seconds.
- `pnpm exec prettier --check extension/src/globalListingNavigation.ts extension/tests/globalListingNavigation.test.ts extension/package.json` in `C:\RE\re-vscode`: **passed** in 0.93 seconds. The earlier all-file check failed in about 1.91 seconds, and whole-file formatting took 5.08 seconds before unrelated churn was removed.
- `git diff --check` in `C:\RE\re-vscode`: **passed** after the final edits.
- `pnpm run dev:extension:real:migration` in `C:\RE\re-vscode`: **exit code 0** in 28.7 seconds. It built contracts, webview, extension, and the real backend, prepared the development extension, and reported that it started the migration-mode Extension Development Host. The build emitted a non-blocking Vite notice that one minified Webview chunk exceeds 500 kB.
- The C: volume had **17.9 GiB free** before the integrated build. `RECODE_MIGRATION_SOURCE_PATH` was unset, so the launcher will use its bundled migration fixture.

No native mouse interaction was manually exercised; the focused unit tests cover marker filtering, stable-ID address selection, and bounded search continuation. The launched development host is available for the user to verify the complete editor-to-Listing click flow.

## Performance and Process Reflection

Elapsed wall time was about 9 minutes 45 seconds at the final validation timestamp (18:41:42 UTC; task start 18:31:57 UTC). Investigation took about 2 minutes, implementation and report work about 3 minutes, and validation/build about 3 minutes. Focused test runs took 0.8-1.9 seconds each; type checks took about 3-7 seconds each; ESLint took 5.9-32 seconds per run; the integrated migration build and launch took 28.7 seconds. The task incurred one failed typecheck (fixed the outcome union), one failed initial formatter check, and about 5 seconds of avoidable whole-file formatting churn that was reverted. No agents, worktrees, rebases, or duplicated implementation were used. A similar task would be faster by checking formatter compliance before writing whole existing files and keeping checks scoped to changed files. Reusing the existing indexed search and Listing APIs avoided a backend RPC change; the final migration launch succeeded.

## Final Outcome

Reverse navigation is implemented, focused checks pass, and `dev:extension:real:migration` successfully started the real-backend Extension Development Host. The implementation preserves existing Listing-to-declaration navigation. A native mouse-click rehearsal remains for the user; very common names whose symbol ID is absent from the bounded 90-result search window are logged as a navigation failure rather than mapped to a different global.
